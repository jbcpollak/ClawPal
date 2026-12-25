# Countertop case

A two-part, screwless case for the **Waveshare ESP32-S3-Touch-LCD-4.3** (not the 4.3B). The screen leans back 30°.

![Case seen from the front and the back](preview.png)

| File | What it is |
|---|---|
| `clawpal-case.sc` | SolidCraft design, fully parametric, shown assembled |
| `clawpal-case.step` | Both parts for other CAD programs |
| `clawpal-case-front.stl`, `clawpal-case-back.stl` | Ready to print, already turned the right way up |
| `clawpal-case.ts`, `build.py` | Script that builds the design; `python3 hardware/build.py` regenerates every file above |

`build.py` overwrites `clawpal-case.sc`, so make lasting changes in `clawpal-case.ts`, or stop using the script.

## Printing

- PETG is the better choice because the clips flex; PLA should survive occasional opening.
- 0.2 mm layers, 3 or more walls, no supports. The inside of the rounded rear edge is a short bridge and may look rough.
- The front prints face down, the back prints on its open rim.

## Assembly

1. Lay the front face down and lower the board in, screen first, USB ports towards the two side openings.
2. Push the back on until the four clips click (two on top, two underneath). Its corner posts hold the board by its standoffs.
3. Optional: stick 10 mm rubber feet in the recesses. The case is light, so a firm push at the top of the screen (about 1.2 N by
   calculation) can tip it. Weight taped to the floor inside, near the front, helps.

To open it, press the clips in through their slots with a small screwdriver while pulling the halves apart.

Seen from the front, the right side has UART (upper) and USB (lower); the top has pinholes for RST (left) and BOOT (right).
The microSD slot and the pin connectors are only reachable with the case open.

## Adjusting the fit

Change these in the design's parameters:

- `stack`: glass front to PCB back. Waveshare's drawing says 8.8 mm, its 3D model 8.5 mm; the case uses 8.8. If the board
  rattles, measure yours, or put a thin foam dot on each corner post.
- `gap`: space around the board. `hook`: how far the clips catch. `clip_gap`: play between the two parts.
- `tilt`: lean from vertical (20° to 35° rebuilds cleanly).

Dimensions come from Waveshare's
[drawing](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3) and
[3D model](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4in3_3D_Drawing.zip).
