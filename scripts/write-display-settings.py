"""Write the display's look over USB.

Builds a fresh NVS settings partition holding plain `theme` and `accent` values in the "buddy"
namespace and flashes it with esptool. The firmware reads the look when no saved settings
(`display_cfg`) exist, which is the case after this: the whole partition is replaced, so any other
stored settings (Wi-Fi, saved display settings) are erased too. No pairing: over USB the display
takes the host's requests unsigned (docs/PROTOCOL.md).

Usage, in the ESP-IDF environment, or on a Mac with Docker (scripts/mac_idf.py):
  python scripts/write-display-settings.py --port /dev/ttyACM0                  (studio look)
  python scripts/write-display-settings.py --theme crab --port /dev/ttyACM0
  python scripts/write-display-settings.py --output nvs.bin   (build the image only)

--cats sets the display up to run on its own, with no PC after this: Home turns between the clock, the weather and
whose turn it is to feed the cats, the apps a PC feeds are off, and it keeps the clock's zone and the weather's place, which the PC otherwise sends. Join Wi-Fi in
its Wi-Fi app afterwards. The names go only into the display's flash (and any --output image):
  python scripts/write-display-settings.py --port /dev/ttyACM0 --cats --timezone America/New_York \\
      --city "New York" --latitude 40.71 --longitude -74.01 --12-hour --fahrenheit --names "One,Two,Three,Four"
"""
from pathlib import Path
import argparse, csv, json, os, shutil, subprocess, sys, tempfile

import mac_idf

# The NVS generator and esptool need ESP-IDF's own Python; restart under it when started any other
# way (such as from linux/.venv).
_IDF_ENV = os.environ.get('IDF_PYTHON_ENV_PATH')
if _IDF_ENV and (Path(_IDF_ENV) / 'bin/python').exists() and Path(sys.executable) != Path(_IDF_ENV) / 'bin/python':
    os.execv(Path(_IDF_ENV) / 'bin/python', [str(Path(_IDF_ENV) / 'bin/python'), __file__, *sys.argv[1:]])

ROOT = Path(__file__).resolve().parents[1]


def nvs_partition():
    """Offset and size of the NVS partition; every partition table keeps it in the same place."""
    found = set()
    for table in sorted((ROOT / 'firmware').glob('partitions*.csv')):
        for row in csv.reader(line for line in table.read_text(encoding='utf-8').splitlines() if line.strip() and not line.startswith('#')):
            cells = [cell.strip() for cell in row]
            if cells[0] == 'nvs':
                found.add((cells[3], cells[4]))
    if len(found) != 1:
        sys.exit(f'Expected one NVS partition placement across firmware/partitions*.csv, found {sorted(found)}')
    return found.pop()


def cats_rows(args, parser, accent):
    """The NVS rows that make a standalone cats display: its whole settings record, and the names."""
    sys.path.insert(0, str(ROOT / 'linux'))
    from clawpal_linux.clock import host_timezone
    zone = host_timezone(args.timezone) if args.timezone else None
    if not zone:
        parser.error('--cats needs --timezone, a zone name such as America/New_York')
    if args.latitude is None or args.longitude is None or not (-90 <= args.latitude <= 90 and -180 <= args.longitude <= 180):
        parser.error('--cats needs --latitude and --longitude for the weather')
    if not 0 < len(args.city.encode()) < 64:
        parser.error('--city must be 1 to 63 bytes')
    record = {
        'schema': 14, 'language': 'en', 'theme': args.theme, 'accent': accent, 'show_version': False, 'hide_frame': False,
        'apps_off': ['pc_monitor', 'music', 'codex', 'claude', 'shortcuts', 'audio', 'printer', 'pins'],
        'home_order': ['cats', 'lunch', 'weather', 'clock'], 'offline_app': 'home',
        'use_24h': not args.twelve_hour, 'weather_enabled': True, 'weather_fahrenheit': args.fahrenheit,
        'city': args.city, 'latitude': args.latitude, 'longitude': args.longitude, 'timezone': zone,
        'dim_behavior': 1, 'dim_after_seconds': 60, 'dim_brightness': 40, 'home_dim_seconds': 0,
        # Bright while the sun is up, dimmed after, and dark from midnight to 6:30; a touch brightens it.
        'dim_by_sun': True, 'night_enabled': True, 'night_start': 0, 'night_end': 6, 'night_end_minute': 30}
    rows = [['display_cfg', 'data', 'string', json.dumps(record, separators=(',', ':'))], ['timezone', 'data', 'string', zone]]
    if args.names:
        names = [name.strip() for name in args.names.split(',')]
        if len(names) != 4 or not all(0 < len(name) <= 12 and name.isascii() and name.isprintable() for name in names):
            parser.error('--names needs four names of 1 to 12 plain characters, separated by commas')
        rows += [['cats', 'namespace', '', ''], ['names', 'data', 'string', ','.join(names)]]
    return rows


def on_mac(args):
    """Makes the image in ESP-IDF's container, then keeps it or flashes it from the Mac. It may hold names, so the
    working copy goes when this ends."""
    given, skip = [], False
    for argument in sys.argv[1:]:
        if skip or argument.startswith(('--port=', '--output=')):
            skip = False
        elif argument in ('--port', '--output'):
            skip = True
        else:
            given.append(argument)
    with tempfile.TemporaryDirectory() as folder:
        image = Path(folder).resolve() / 'nvs.bin'
        if code := mac_idf.run(Path(__file__).resolve(), *given, '--output', str(image), mount=image.parent):
            sys.exit(code)
        if args.output:
            shutil.copyfile(image, args.output)
            print(f'Copied to {args.output}')
            return
        mac_idf.flash(args.port, nvs_partition()[0], str(image))
    print('Display settings written')


def main():
    looks = json.loads((ROOT / 'themes/themes.json').read_text(encoding='utf-8'))
    themes = {theme['id']: theme for theme in looks['themes']}
    accents = [accent['id'] for accent in looks['accents']]
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0], allow_abbrev=False)
    parser.add_argument('--theme', default='studio', choices=list(themes))
    parser.add_argument('--accent', choices=accents, help='used by looks with accents (see themes/themes.json)')
    cats = parser.add_argument_group('a standalone cat-feeding display')
    cats.add_argument('--cats', action='store_true', help='show the feeding on Home and need no PC')
    cats.add_argument('--timezone', help='a zone name, e.g. America/New_York')
    cats.add_argument('--city', default='Weather', help='the name shown with the weather')
    cats.add_argument('--latitude', type=float)
    cats.add_argument('--longitude', type=float)
    cats.add_argument('--12-hour', dest='twelve_hour', action='store_true')
    cats.add_argument('--fahrenheit', action='store_true')
    cats.add_argument('--names', help='the four people in turn order, separated by commas')
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument('--port', help='flash over USB, e.g. /dev/ttyACM0, or auto to find the display')
    target.add_argument('--output', type=Path, help='only write the NVS image to this file')
    args = parser.parse_args()
    extra = cats_rows(args, parser, args.accent or accents[0]) if args.cats else []
    if args.accent and not themes[args.theme]['flags'].get('accents'):
        print(f'Note: the {args.theme} look ignores accents; saving {args.accent} anyway for a later look.')

    if mac_idf.needed():
        return on_mac(args)

    idf = os.environ.get('IDF_PATH')
    generator = Path(idf or '') / 'components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py'
    if not generator.exists():
        sys.exit('ESP-IDF not found: run this in the ESP-IDF environment (. /opt/esp/idf/export.sh)')
    offset, size = nvs_partition()
    with tempfile.TemporaryDirectory() as folder:
        values = Path(folder) / 'settings.csv'
        rows = [['key', 'type', 'encoding', 'value'], ['buddy', 'namespace', '', ''], ['theme', 'data', 'string', args.theme]]
        if args.accent:
            rows.append(['accent', 'data', 'string', args.accent])
        rows += extra
        with values.open('w', newline='', encoding='utf-8') as out:
            csv.writer(out).writerows(rows)
        image = args.output or Path(folder) / 'nvs.bin'
        subprocess.run([sys.executable, str(generator), 'generate', str(values), str(image), size], check=True,
                       stdout=subprocess.DEVNULL)
        if args.output:
            print(f'Wrote {image} for the NVS partition at {offset}')
            return
        # default_reset puts the display into download mode over its USB port; hard_reset restarts it.
        subprocess.run([sys.executable, '-m', 'esptool', '--chip', 'esp32s3', *([] if args.port == 'auto' else ['--port', args.port]),
                        '--before', 'default_reset', '--after', 'hard_reset', 'write_flash', offset, str(image)], check=True)
    print(f'Display settings written: theme={args.theme}' + (f', accent={args.accent}' if args.accent else ''))


if __name__ == '__main__':
    main()
