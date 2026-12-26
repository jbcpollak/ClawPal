#!/usr/bin/env python3
"""Draw the ClawPal cats' sprite sheets: the orange tabby and the grey one.

Python standard library only. Each mood is a function of the frame number that stacks
hand-placed pixel parts; every part gets a one-pixel ink outline. Writes
assets/mascot/<cat|greycat>/<cat|greycat>_<state>_sheet.png and palette.json; run generate_mascot.py afterwards.
--check compares the pixels without writing.
"""

import argparse
import json
import math
import struct
import zlib

from generate_mascot import COLUMNS, ROWS, SIZE, SOURCE, STATES, read_rgba_png

FRAMES = COLUMNS * ROWS
PALETTE = {
    "ink": "#432321", "fur": "#FF9548", "stripe": "#DB6A2B", "cream": "#FFE6C8", "pink": "#FF8E9B",
    "metal": "#B5BAC4", "metal_shadow": "#9099A8", "blue": "#448EB9", "sky": "#7DBFDA", "gold": "#FFBD55",
    "gold_shadow": "#D38A36", "paper": "#FFF0CE", "red": "#E33842", "cloud": "#DEE8EF", "cloud_edge": "#687E96",
}
KEYS = {"F": "fur", "S": "stripe", "C": "cream", "P": "pink", "I": "ink", "M": "metal", "m": "metal_shadow",
        "B": "blue", "K": "sky", "G": "gold", "g": "gold_shadow", "W": "paper", "R": "red", "L": "cloud", "E": "cloud_edge"}

# Left halves; mirrored around the middle of the 48-pixel frame.
EARS_UP = ("..F..........",
           "..FF.........",
           ".FFFF........",
           ".FPFFF.......",
           ".FPPFF.......")
EARS_FLAT = (".............",
             ".............",
             ".............",
             "FFF..........",
             "FPPFF........")
SKULL = ("..FFFFFFFSFFS",
         ".FFFFFFFFSFFS",
         "FFFFFFFFFSFFS",
         "FFFFFFFFFFFFF",
         "FFFFFFFFFFFFF",
         "SSFFFFFFFFFFF",
         "FFFFFFFFFFFFF",
         "SSFFFFFFFFCCC",
         "FFFFFFFFFCCCC",
         "FFFFFFFFCCCCC",
         ".FFFFFFFCCCCC",
         "..FFFFFFFCCCC",
         "....FFFFFFCCC")
BODY = ("..FFFCCC",
        ".FFFFCCC",
        ".FFFFCCC",
        "SFFFFCCC",
        "FFFFFFCC",
        "SFFFFFFF",
        "FFFIFFFF",
        "FFFIFFFI",
        "FFFICCCI",
        ".FFICCCI")
LOAF = ("....FFFFFFFFFFF",
        "..FFFFFFFFFFFFF",
        ".SFFFFFFFFFFFFF",
        ".SFFFFFFFFFFFFF",
        "FFFFFFFFFFFFFFF",
        "SFFFFFFFFFFFFFF",
        "SFFFFFFFFFFFFFF",
        "FFFFFFFFFFFFFFF",
        ".FFFFFFFFFFFFFF")
# The grey tabby's markings: an M on the brow, barred cheeks, flanks and back.
GREYCAT_SKULL = ("..FFFFFSFFFFF",
                 ".FFFFFFSSFFFF",
                 "FFFFFFFSFSFFS",
                 "FFFFFFFSFFSSS",
                 "FFFFFFFFFFFFF",
                 "SSSFFFFFFFFFF",
                 "FFFFFFFFFFFFF",
                 "SSSFFFFFFFCCC",
                 "FFFFFFFFFCCCC",
                 "SSFFFFFFCCCCC",
                 ".FFFFFFFCCCCC",
                 "..FFFFFFFCCCC",
                 "....FFFFFFCCC")
GREYCAT_BODY = ("..FFFCCC",
                ".SSSFCCC",
                ".FFFFCCC",
                "SSSFFCCC",
                "FFFFFFCC",
                "SSSFFFFF",
                "FFFIFFFF",
                "SSFIFFFI",
                "FFFICCCI",
                ".FFICCCI")
GREYCAT_LOAF = ("....FFFSFFFSFFF",
                "..FFFFFSFFFSFFF",
                ".SFFFFFSFFFSFFF",
                ".SFFSFFSFFFSFFF",
                "FFFFSFFFFFFFFFF",
                "SSFFSFFFFFFFFFF",
                "SFFFFFFFFFFFFFF",
                "FFFFFFFFFFFFFFF",
                ".FFFFFFFFFFFFFF")
# What each cat changes from the orange one: colours, then head, body and lying body.
COATS = {
    "cat": ({}, SKULL, BODY, LOAF),
    "greycat": ({"ink": "#262932", "fur": "#8F96A1", "stripe": "#4C525E", "cream": "#F2F1EC", "pink": "#F59AA5"},
             GREYCAT_SKULL, GREYCAT_BODY, GREYCAT_LOAF),
}
ORANGE = dict(PALETTE)
HEAD_Y = 14
BODY_Y = 32


def wear(coat):
    global PALETTE, SKULL, BODY, LOAF
    colors, SKULL, BODY, LOAF = COATS[coat]
    PALETTE = {**ORANGE, **colors}


def art(rows, x, y):
    return {(x + i, y + j): KEYS[c] for j, row in enumerate(rows) for i, c in enumerate(row) if c != "."}


def mirrored(rows, y, dx=0):
    return art([row + row[::-1] for row in rows], SIZE // 2 - len(rows[0]) + dx, y)


def flip(part):
    return {(SIZE - 1 - x, y): c for (x, y), c in part.items()}


def paint(canvas, part, outline=True):
    if outline:
        for x, y in part:
            for near in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if near not in part:
                    canvas[near] = "ink"
    canvas.update(part)


def limb(points, color="fur", width=3, tip=None, rings=False):
    """A round-ended stroke through the points; the last few pixels may take a tip colour."""
    path = []
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        steps = max(1, int(math.hypot(bx - ax, by - ay) * 2))
        path += [(ax + (bx - ax) * i / steps, ay + (by - ay) * i / steps) for i in range(steps)]
    path.append(points[-1])
    part = {}
    for i, (px, py) in enumerate(path):
        left = len(path) - 1 - i
        shade = tip if tip and left < 6 else "stripe" if rings and (left // 4) % 3 == 0 else color
        reach = (width - 1) / 2
        for y in range(math.floor(py - reach), math.ceil(py + reach) + 1):
            for x in range(math.floor(px - reach), math.ceil(px + reach) + 1):
                if (x - px) ** 2 + (y - py) ** 2 <= (width / 2) ** 2:
                    part[x, y] = shade
    return part


def tail(sway=0, base=(31, 40), puffed=False, lift=0):
    """Sways its upper half: 0 upright to 3 leaning out."""
    x, y = base
    points = [(x, y), (x + 5, y - 1), (x + 8, y - 5 - lift), (x + 7 + sway, y - 10 - lift), (x + 6 + sway * 2, y - 14 - lift + sway)]
    return limb(points, width=5 if puffed else 3.4, tip=None if puffed else "cream", rings=True)


def head(canvas, dx=0, dy=0, eyes="open", mouth="smile", ears="up", whiskers=True, blush=True, twitch=False):
    y = HEAD_Y + dy
    flaps = mirrored(EARS_FLAT if ears == "flat" else EARS_UP, y, dx)
    if twitch:  # The right ear flicks down a little.
        flaps = {(a, b + (1 if a > 24 + dx else 0)): c for (a, b), c in flaps.items()}
    skull = {**flaps, **mirrored(SKULL, y + 5, dx)}
    paint(canvas, skull)
    left, right, top = 16 + dx, 30 + dx, y + 11
    dots = {}
    for side, x in enumerate((left, right)):
        if eyes in ("open", "up", "side"):
            shift = -1 if eyes == "up" else 0
            for j in range(4):
                for i in range(2):
                    dots[x + i + (1 if eyes == "side" else 0), top - 1 + j + shift] = "ink"
            dots[x + (1 if eyes in ("side", "up") else 0), top - 1 + shift] = "cream"
        elif eyes == "happy":
            for i, j in ((-1, 1), (0, 0), (1, 0), (2, 1)):
                dots[x + i, top + j] = "ink"
        elif eyes == "closed":
            for i, j in ((-1, 0), (0, 1), (1, 1), (2, 0)):
                dots[x + i, top + 1 + j] = "ink"
        elif eyes == "blink":
            for i in (-1, 0, 1, 2):
                dots[x + i, top + 1] = "ink"
        elif eyes == "sad":
            for j in range(3):
                for i in range(2):
                    dots[x + i, top + j] = "ink"
            for i in range(3):  # Worried brows.
                dots[(x + i, top - 2 - i // 2) if side == 0 else (x + 1 - i, top - 2 - i // 2)] = "stripe"
        elif eyes == "cross":
            for i in range(5):
                for a in (i, i + 1, 4 - i, 5 - i):  # Two pixels thick, to read at 48 pixels.
                    dots[x - 2 + a, top - 2 + i] = "red"
    if blush and eyes != "cross":
        for a in (13, 14, 33, 34):
            dots[a + dx, y + 15] = "pink"
    nose = y + 13
    dots[23 + dx, nose] = dots[24 + dx, nose] = "pink"
    if mouth == "smile":
        for a, b in ((20, 1), (23, 1), (24, 1), (27, 1), (21, 2), (22, 2), (25, 2), (26, 2)):
            dots[a + dx, nose + b] = "ink"
    elif mouth == "open":
        for a in range(21, 27):
            dots[a + dx, nose + 1] = "ink"
        for a in range(22, 26):
            dots[a + dx, nose + 2] = "ink" if a in (22, 25) else "pink"
            dots[a + dx, nose + 3] = "pink" if a in (23, 24) else "ink"
    elif mouth == "frown":
        for a, b in ((23, 2), (24, 2), (22, 3), (25, 3)):
            dots[a + dx, nose + b] = "ink"
    elif mouth == "small":
        for a, b in ((23, 2), (24, 2)):
            dots[a + dx, nose + b] = "ink"
    elif mouth == "breath":
        for a, b in ((23, 2), (24, 2), (23, 3), (24, 3)):
            dots[a + dx, nose + b] = "ink"
    if whiskers:
        droop = 1 if ears == "flat" else 0
        for a, b in ((8, 11 + droop), (9, 11), (8, 14 + droop), (9, 14)):
            dots[a + dx, y + b] = dots[47 - a + dx, y + b] = "cream"
    canvas.update(dots)


def body(canvas, dy=0):
    paint(canvas, mirrored(BODY, BODY_Y + dy) if not dy else
          {p: c for p, c in mirrored(BODY, BODY_Y + dy).items() if p[1] <= 41} | mirrored(BODY[-1:], 41))


def paw(x, y):
    """A round 5 x 5 mitt with its top-left at (x, y)."""
    return art((".FFF.", "FFFFF", "CCCCC", "CCCCC", ".CCC."), x, y)


def arm(canvas, shoulder, hand):
    """An arm from the shoulder to a paw centred on hand."""
    paint(canvas, limb((shoulder, hand), width=4) | paw(hand[0] - 2, hand[1] - 2))


def beckon(canvas, side, dy=0, folded=False):
    """A short raised arm like a maneki-neko's: bent up from the shoulder, the paw
    in front of the edge of the cheek.

    The paw shows its toe beans, or folds forward to beckon. side is "left" or "right"."""
    # Slimmer than the paw, or it reads as a flexed bicep; the cream mitt stands out on the cheek.
    part = limb([(16, 36), (14, 35.5), (13, 34)], width=2.9)
    part |= art((".FFF.", "FFFFF", "FFFFF", "CCCCC", ".CCC."), 11, 31) if folded else \
        art((".CCC.", "CPCPC", "CCCCC", "CPPPC", ".CCC."), 11, 29)
    part = {(x, y + dy): c for (x, y), c in part.items()}
    paint(canvas, part if side == "left" else flip(part))


def step(n, values, hold):
    return values[n // hold % len(values)]


def sit(canvas, n, **face):
    """The resting cat: slow breaths, a swaying tail."""
    dy = step(n, (0, 1), 12)
    paint(canvas, tail(step(n, (0, 1, 2, 1), 6)))
    body(canvas)
    head(canvas, dy=dy, **face)


def sun(canvas, n):
    disc = {}
    for y in range(2, 20):
        for x in range(22, 42):
            d = math.hypot(x - 32.5, y - 11.5)
            if d <= 8.6:
                disc[x, y] = "gold_shadow" if d > 7.7 else "gold"
    for p in ((28, 7), (29, 6), (30, 6), (28, 8)):
        disc[p] = "paper"
    canvas.update(disc)
    for i in range(8):
        turn = i * math.pi / 4 + (math.pi / 8 if n // 6 % 2 else 0)
        x, y = round(32 + 12 * math.cos(turn)), round(11 + 11 * math.sin(turn))
        for a in (0, 1):
            for b in (0, 1):
                if 0 <= x + a < SIZE and 0 <= y + b < 20:
                    canvas[x + a, y + b] = "gold"


def cloud(canvas, x, y, fill, shade, w=30):
    part = {}
    lumps = ((.17, 6, 3.4), (.42, 4, 4.4), (.68, 5, 3.8), (.88, 6.8, 2.8))
    for b in range(9):  # Flat underneath.
        for a in range(w):
            if any((a - cx * w) ** 2 / (w / 30 * r * 1.25) ** 2 + min(0, b - cy) ** 2 / r ** 2 <= 1 for cx, cy, r in lumps):
                part[x + a, y + b] = shade if b >= 7 else fill
    for a, b in part:
        for near in ((a - 1, b), (a + 1, b), (a, b - 1), (a, b + 1)):
            if near not in part:
                canvas[near] = "cloud_edge"
    canvas.update(part)


def happy(c, n):
    beat = n % 12
    hop = (0, -1, -3, -4, -3, -1, 0, -1, -3, -4, -3, -1)[beat]
    tip = 38 if beat < 6 else 36  # The tail wags low, clear of the raised arm.
    paint(c, limb([(31, 39 + hop), (37, 40 + hop), (41, tip + hop)], width=3.4, tip="cream", rings=True))
    paint(c, {(x, y + hop): v for (x, y), v in mirrored(BODY, BODY_Y).items()})
    head(c, dy=hop, eyes="happy", mouth="open")
    beckon(c, "left", hop, folded=beat in (4, 5, 6, 7))
    beckon(c, "right", hop, folded=beat in (10, 11, 0, 1))
    if hop <= -3:
        for x, y in ((23, 7), (24, 7), (23, 8), (24, 8), (23, 9), (24, 9), (6, 15), (7, 15), (6, 14), (41, 14), (41, 15), (40, 15)):
            c[x, y] = "gold"


def idle(c, n):
    sit(c, n, eyes="blink" if n in (30, 31, 43) else "open", twitch=n in (18, 19, 21))


def thinking(c, n):
    phase = n // 6
    sway = step(n, (0, 1, 2, 1), 6)
    paint(c, tail(sway))
    body(c)
    head(c, dy=1 if phase in (3, 4, 5) else 0, eyes="up" if phase in (2, 3, 4, 5) else "open", mouth="small")
    y = 1 if phase in (3, 4, 5) else 0
    paint(c, paw(16, 31 + y + (1 if phase in (2, 3, 4, 5) and n % 12 >= 6 else 0)))
    dots = [(37, 16), (39, 13)][:max(0, min(2, phase - 1))]
    if phase == 7:
        dots = [(37, 16)]
    for x, yy in dots:
        for p in ((x, yy), (x + 1, yy), (x, yy + 1), (x + 1, yy + 1)):
            c[p] = "blue"
    if phase in (3, 4, 5, 6):
        c.update(art((".BBB.", "BB.BB", "...BB", "..BB.", "..B..", ".....", "..B.."), 40, 4))


def gear(cx, cy, turned):
    part = {}
    for y in range(-7, 8):
        for x in range(-7, 8):
            d = math.hypot(x, y)
            tooth = max(abs(abs(x) - 4), abs(abs(y) - 4)) <= 1 if turned else min(abs(x), abs(y)) <= 1 and d < 6.6
            if d <= 1.5:
                part[cx + x, cy + y] = "ink"
            elif d <= 4.4 or tooth:
                part[cx + x, cy + y] = "metal_shadow" if y > 2 else "metal"
    return part


def working(c, n):
    turned = n // 4 % 2
    push = n // 4 % 4
    paint(c, flip(tail(step(n, (0, 1, 2, 1), 4))))
    body(c)
    head(c, dx=-2, dy=1 if push in (1, 2) else 0, eyes="blink" if n in (32, 33) else "side", mouth="smile")
    paint(c, gear(34, 35, turned))
    arm(c, (19, 36), (26, 37 if push in (0, 3) else 35))
    arm(c, (40, 40), (42, 36 if push in (0, 3) else 34))
    if push == 1:
        for p in ((44, 25), (44, 26), (46, 23), (46, 24)):
            c[p] = "metal"


def sleeping(c, n):
    breath = 0 if n % 24 < 12 else 1
    paint(c, {p: v for p, v in mirrored(LOAF, 31 - breath, 4).items()} | mirrored(LOAF[-1:] * 3, 39, 4))
    head(c, dx=-5, dy=9 - breath, eyes="closed", mouth="breath" if breath else "small")
    # The tail curls round the front.
    paint(c, limb([(40, 36), (39, 39), (33, 40.5), (25, 40.5)], width=3.4, tip="cream", rings=True))
    small = ("BBB", ".B.", "BBB")
    medium = ("BBBB", "..B.", ".B..", "BBBB")
    big = ("BBBBB", "...B.", "..B..", ".B...", "BBBBB")
    phase = n // 6
    if phase in (1, 2, 3, 4, 5):
        c.update(art(small, 34, 19))
    if phase in (3, 4, 5, 6):
        c.update(art(medium, 37, 12))
    if phase in (4, 5, 6, 7):
        c.update(art(big, 42, 4))


def carrying(c, n):
    stride = n // 4 % 4
    dy = 1 if stride in (1, 3) else 0
    lean = {0: 0, 1: 0, 2: 1, 3: 1}[stride]
    paint(c, tail(step(n, (0, 1, 2, 1), 4), base=(31, 39)))
    paint(c, {(x, y): v for (x, y), v in mirrored(BODY[:-2], BODY_Y).items()})
    for x, up in ((16, stride == 0), (27, stride == 2)):  # Little steps.
        paint(c, paw(x, 37 - (2 if up else 0)))
    head(c, dx=lean, dy=dy - 3, eyes="blink" if n in (24, 25) else "open", mouth="small")
    box = {(x, y): "gold" for x in range(16, 32) for y in range(30, 38)}
    for (x, y) in list(box):
        if y >= 36 or x >= 30:
            box[x, y] = "gold_shadow"
        if x in (23, 24):
            box[x, y] = "paper"
        if y == 32 and x not in (23, 24):
            box[x, y] = "gold_shadow"
    paint(c, {(x + lean, y + dy): v for (x, y), v in box.items()})
    paint(c, paw(12 + lean, 33 + dy))
    paint(c, paw(31 + lean, 33 + dy))


def typing(c, n):
    beat = n // 3 % 4
    left, right = beat == 0, beat == 2
    paint(c, tail(step(n, (0, 1, 2, 1), 6), base=(31, 37)))
    body(c)
    head(c, dy=1 if beat % 2 else 0, eyes="blink" if n in (36, 37, 38) else "open")
    board = {}
    for y in range(38, 45):
        for x in range(8, 40):
            row, key = (y - 39) // 2, (x - 9) % 4
            board[x, y] = "metal_shadow" if y == 44 else "metal"
            if 39 <= y <= 43 and (y - 39) % 2 == 0 and 9 <= x <= 38 and key < 3:
                board[x, y] = "paper"
    for x in range(17, 30):
        board[x, 43] = "paper"
    if left:
        board.update({(x, 41): "blue" for x in range(13, 16)})
    if right:
        board.update({(x, 41): "blue" for x in range(33, 36)})
    paint(c, board)
    paint(c, paw(14, 36 if left else 33))
    paint(c, paw(29, 36 if right else 33))
    if left:
        for p in ((5, 35), (5, 36), (3, 33)):
            c[p] = "gold"
    if right:
        for p in ((42, 35), (42, 36), (44, 33)):
            c[p] = "gold"


def music(c, n):
    sway = step(n, (-1, 0, 1, 0), 4)
    dy = 1 if n // 4 % 2 else 0
    paint(c, tail(step(n, (0, 1, 2, 1), 4)))
    body(c)
    head(c, dx=sway, dy=dy, eyes="happy", whiskers=False)
    band = {}
    for x in range(12, 36):
        y = 13 + round(5 * (abs(x - 23.5) / 12) ** 2.4)
        band[x + sway, y + dy + 2] = "metal"
        band[x + sway, y + dy + 3] = "metal_shadow"
    paint(c, band)
    cup = art((".BB.", "KBBB", "KBBB", "BBBB", "BBBB", "BBBB", ".BB."), 8 + sway, 21 + dy)
    paint(c, cup)
    paint(c, art((".BB.", "KBBB", "KBBB", "BBBB", "BBBB", "BBBB", ".BB."), 36 + sway, 21 + dy))
    phase = n // 4 % 6
    if phase < 4:
        c.update(art(("..GG", "..G.", "..G.", "GGG.", "GG.."), 3, 13 - phase))
    if phase >= 2:
        c.update(art((".BBBB", ".B..B", ".B..B", "BB.BB", "BB.BB"), 41, 13 - (phase - 2)))


def error(c, n):
    shake = (0, 1, 0, -1)[n // 2 % 4] if n % 24 < 8 else 0
    paint(c, tail(1, puffed=True, lift=1))
    body(c)
    head(c, dx=shake, eyes="cross", mouth="frown", ears="flat")
    if n % 24 < 16:
        c.update(art(("RR", "RR", "RR", "RR", "..", "RR"), 23, 8))


def sunny(c, n):
    sun(c, n)
    dy = step(n, (0, 1), 12)
    paint(c, tail(step(n, (0, 1, 2, 1), 6)))
    body(c)
    head(c, dy=dy, eyes="happy")
    beckon(c, "left", folded=n // 6 % 2 == 1)


def cloudy(c, n):
    drift = step(n, (0, 1, 2, 1), 12)
    cloud(c, 4 + drift, 2, "cloud", "metal", 30)
    cloud(c, 26 - drift, 5, "cloud", "metal", 20)
    paint(c, flip(tail(step(n, (0, 1, 2, 1), 6))))
    body(c)
    head(c, dy=2 - step(n, (0, 1), 12), eyes="blink" if n in (30, 31) else "up")
    beckon(c, "right", folded=n // 6 % 2 == 1)


def rainy(c, n):
    n %= 24
    for x in range(9, 39):
        for y in range(41, 45):
            if (x - 23.5) ** 2 / 15.5 ** 2 + (y - 42.5) ** 2 / 2.2 ** 2 <= 1:
                c[x, y] = "blue"
    for x, w in ((13 + n // 6 % 2, 4), (30 - n // 6 % 2, 5)):
        for i in range(w):
            c[x + i, 43] = "sky"
    # Sodden: the tail lies down and the ears are flat.
    paint(c, limb([(31, 39), (36, 40), (41, 39), (43, 37)], tip="cream", rings=True, width=3.4))
    paint(c, {(x, y): v for (x, y), v in mirrored(BODY, BODY_Y).items() if y <= 41})
    head(c, dy=2 if n // 12 else 1, eyes="blink" if n in (20, 21) else "sad", mouth="frown", ears="flat", blush=False)
    cloud(c, 9 + (1 if n // 12 else 0), 3, "metal", "metal_shadow", 30)
    for x, start in ((4, 0), (8, 14), (13, 6), (20, 18), (29, 10), (36, 2), (40, 16), (44, 8)):
        y = 13 + (n // 2 * 4 + start) % 24 if x in (4, 8, 40, 44) else 13 + (n // 2 * 2 + start) % 24
        limit = 40 if x in (4, 44) else 36 if x in (8, 40) else 16
        if y <= limit:
            c[x, y] = c[x, y + 1] = "sky"


def night(c, n):
    moon = {}
    for y in range(0, 22):
        for x in range(22, 48):
            d = math.hypot(x - 38.5, y - 9)
            if d <= 8.4 and math.hypot(x - 42.5, y - 7) > 7.3:
                moon[x, y] = "gold_shadow" if d > 7.5 else "paper"
    c.update(moon)
    for i, (x, y) in enumerate(((6, 8), (17, 5), (43, 6), (4, 20))):
        c[x, y] = "gold"
        if (n // 6 + i) % 4 == 0:
            for p in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                c[p] = "gold"
    sit(c, n, eyes="blink" if n in (32, 33) else "up")


def sheet(state):
    draw = globals()[state]
    colors = {name: tuple(bytes.fromhex(value[1:])) + (255,) for name, value in PALETTE.items()}
    pixels = bytearray(SIZE * COLUMNS * SIZE * ROWS * 4)
    for n in range(FRAMES):
        canvas = {}
        draw(canvas, n)
        left, top = n % COLUMNS * SIZE, n // COLUMNS * SIZE
        for (x, y), name in canvas.items():
            if not (0 <= x < SIZE and 0 <= y < SIZE):
                raise ValueError(f"{state} frame {n} leaves its cell at {x}, {y}")
            at = ((top + y) * SIZE * COLUMNS + left + x) * 4
            pixels[at:at + 4] = bytes(colors[name])
    return pixels


def png(pixels):
    width, height = SIZE * COLUMNS, SIZE * ROWS
    raw = b"".join(b"\0" + bytes(pixels[y * width * 4:(y + 1) * width * 4]) for y in range(height))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compare the sheets' pixels without writing")
    args = parser.parse_args()
    for coat in COATS:
        wear(coat)
        folder = SOURCE / coat
        if not args.check:
            folder.mkdir(exist_ok=True)
        for state in STATES:
            path, pixels = folder / f"{coat}_{state}_sheet.png", sheet(state)
            if not args.check:
                path.write_bytes(png(pixels))
            elif not path.exists() or read_rgba_png(path) != pixels:
                raise SystemExit(f"Sheet differs from its drawing: {path}")
        if not args.check:
            (folder / "palette.json").write_text(json.dumps(PALETTE, indent=2) + "\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
