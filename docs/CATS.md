# Cats: a feeding schedule without a PC

Home turns between the clock, today's weather and whose turn it is to feed the cats now, with the mascot. The Cat
Schedule app shows the whole day and edits the turns. It all runs on the display. A computer is needed only to flash it; after that, any USB power supply will do.

## Set it up

With the display plugged in, in the devcontainer on Linux or on a Mac with Docker running (there, use `python3`,
`--flash` without a port, and `--port auto`):

```sh
python scripts/build-firmware.py --flash /dev/ttyACM0
python scripts/write-display-settings.py --port /dev/ttyACM0 --cats --timezone America/New_York \
    --city "New York" --latitude 40.71 --longitude -74.01 --12-hour --fahrenheit --names "One,Two,Three,Four"
```

The second command replaces **all** the display's saved settings, Wi-Fi included. `--names` is optional: names can
be typed on the display too. They are kept only in the display's flash, so don't commit them.

Then open **Apps > Wi-Fi** on the display and join your network.

## Use it

- **On Home**, the left side turns every ten seconds. The shortcuts beside
  it turn to their card; tap the weather card for the full forecast, and find the full Cat Schedule in Apps. When the cat asks
  for food, tap it to mark the feeding done; **Undo Feeding** takes that back. Morning is 6:00 to 12:00, afternoon to
  16:00 and evening to 20:00; a late evening feeding can be marked until midnight, and then the cat sleeps until 6:00.
- **In Cat Schedule**, tap a feeding to mark it done, and again to undo. Marks clear at midnight.
- **Schedule**, in its footer, opens the editor. Tap a name to change it.
- **Same every week**: tap a day's feeding to give it to the next person.
- **Taking turns**: the four people take feedings in the order of their names, without end. Each week starts one
  person on, and over four weeks everyone does 21. Tap any feeding to move everyone's turn by one.

- **Look**, in the editor, changes the colours and whether the mascot also shows elsewhere. The display restarts.

Home turns like this on any 800 x 480 display with Cat Schedule among its shortcuts.

## Good to know

- The display has no battery-backed clock. After a power cut it needs Wi-Fi to learn the time, and shows no names
  until it has. The schedule and today's marks survive the power cut.
- It dims after five minutes and goes dark from 23:00 to 05:00. The first tap on a dark screen only wakes it.
- Connecting it to a PC running the Linux host lets that PC change its time zone, place and apps.
