# ClawPal's mascots

- `crab/`: the original sheets by MinimalPulse, supplied by the project owner. Leave them unchanged.
- `cat/`: an orange tabby drawn for this fork by `scripts/draw_cat_mascot.py`.
- `greycat/`: the same cat as a grey tabby, with its own markings, by the same script.

The firmware is built with one of them: `python scripts/build-firmware.py --mascot cat` (the default), `--mascot greycat` or `--mascot crab`. See `THIRD_PARTY_NOTICES.md` for ownership.

Both have thirteen states: happy, idle, thinking, working, sleeping, carrying, typing, music, error, sunny, cloudy, rainy, and night. Each PNG is 384 by 288 pixels: eight columns and six rows of 48 by 48 frames. Read left to right, top to bottom. A sheet has at most 16 colours, transparency included. Preserve palette, transparency, and integer nearest-neighbor rendering. The error state is reserved for problems; it is never a random ambient activity.

Run `python scripts/generate_mascot.py --check` to validate the mascots' generated LVGL pixels against the sheets; omit `--check` to regenerate. To change the cat, edit `scripts/draw_cat_mascot.py`, run it, then regenerate.

The captions are in `languages/`: the crab's in `display`, both cats' in `display_cat`. The code says `crab` where it means any mascot, and the looks keep their ids `crab` and `crabv2`.
