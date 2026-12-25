# ClawPal cat artwork

An orange tabby drawn for this fork by `scripts/draw_cat_mascot.py`; it replaces MinimalPulse's crab. Thirteen states: happy, idle, thinking, working, sleeping, carrying, typing, music, error, sunny, cloudy, rainy, and night.

Each PNG is 384 by 288 pixels: eight columns and six rows of 48 by 48 frames. Read left to right, top to bottom. A sheet may use at most 15 colours and transparency. Render with integer nearest-neighbor scaling. The error state is reserved for problems; it is never a random ambient activity.

To change the cat, edit `scripts/draw_cat_mascot.py`, then run:

```sh
python scripts/draw_cat_mascot.py   # sheets and palette.json
python scripts/generate_mascot.py   # manifest.json and the firmware's LVGL pixels
```

`--check` on either validates its output without writing. The code still says `crab` where it means the mascot (such as `buddy_app_def_t.crab`), and the looks keep their ids `crab` and `crabv2`, which saved settings use.
