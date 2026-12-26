"""ESP-IDF on a Mac without installing it: the firmware tools run in the project's pinned container, and
esptool runs on the Mac itself, because Docker on a Mac can't reach USB devices.

The scripts that need ESP-IDF call this by themselves on a Mac where IDF_PATH isn't set. On Linux, or in an
exported ESP-IDF environment, nothing here is used. Python 3.10+, stdlib only; needs Docker or OrbStack running.
"""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / '.tools' / 'esptool'
# The esptool series in ESP-IDF 5.5.2.
ESPTOOL = 'esptool==4.14.0'
# The board's USB port (Espressif) and its UART port (the CH343 bridge).
BOARD_VIDS = (0x303A, 0x1A86)


def needed():
    return sys.platform == 'darwin' and 'IDF_PATH' not in os.environ


def image():
    """The devcontainer's image, so every build uses the one toolchain."""
    found = re.search(r'^FROM (\S+)', (ROOT / '.devcontainer/Dockerfile').read_text(encoding='utf-8'), re.M)
    return found[1] if found else sys.exit('.devcontainer/Dockerfile names no image')


def run(script, *args, mount=None):
    """Runs one of the repository's scripts in the container and returns its exit code. The repository keeps its
    path, as in the devcontainer, so build folders stay valid."""
    if not shutil.which('docker'):
        sys.exit('This needs Docker on a Mac: install Docker Desktop or OrbStack')
    if subprocess.run(['docker', 'info'], capture_output=True).returncode:
        sys.exit('Docker is installed but not running: start it and try again')
    command = ['docker', 'run', '--rm', '-v', f'{ROOT}:{ROOT}', '-w', str(ROOT),
               '-e', 'GIT_CONFIG_COUNT=1', '-e', 'GIT_CONFIG_KEY_0=safe.directory', '-e', 'GIT_CONFIG_VALUE_0=*']
    if mount:
        command += ['-v', f'{mount}:{mount}']
    return subprocess.run([*command, image(), 'python', str(script), *args]).returncode


def esptool_python():
    """A Python with esptool, in .tools/ (made on first use)."""
    python = TOOLS / 'bin/python'
    check = [str(python), '-c', f'import importlib.metadata as m; assert "esptool==" + m.version("esptool") == "{ESPTOOL}"']
    if not python.exists() or subprocess.run(check, capture_output=True).returncode:
        print(f'Installing {ESPTOOL} in {TOOLS}', file=sys.stderr)
        subprocess.run([sys.executable, '-m', 'venv', '--clear', str(TOOLS)], check=True)
        subprocess.run([str(python), '-m', 'pip', 'install', '--quiet', '--disable-pip-version-check', ESPTOOL], check=True)
    return str(python)


def find_port(python):
    """The board's serial port: its USB port when both are plugged in."""
    listing = 'from serial.tools import list_ports\nfor p in list_ports.comports(): print(p.vid or 0, p.device)'
    lines = subprocess.run([python, '-c', listing], check=True, capture_output=True, text=True).stdout.splitlines()
    ports = [(int(vid), device) for vid, device in (line.split(' ', 1) for line in lines)]
    for vid in BOARD_VIDS:
        found = [device for v, device in ports if v == vid]
        if len(found) > 1:
            sys.exit(f"Several boards are plugged in; name one of these ports: {', '.join(found)}")
        if found:
            return found[0]
    sys.exit('No display found. Plug its USB port in with a data cable; it appears as /dev/cu.usbmodem*')


def flash(port, *args, cwd=None):
    """esptool write_flash on the Mac; `port` may be 'auto'."""
    python = esptool_python()
    port = find_port(python) if port == 'auto' else port
    subprocess.run([python, '-m', 'esptool', '--chip', 'esp32s3', '--port', port, '--baud', '460800',
                    '--before', 'default_reset', '--after', 'hard_reset', 'write_flash', *args], check=True, cwd=cwd)
