#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
"""Draw the App's small icons as alpha masks (white with alpha), supersampled.
The App tints them at run time. Output: assets/icons/*.png

    python tools/gen_icons.py
"""
import os
import sys

import numpy as np
from PIL import Image

SS = 8


def canvas(n):
    ys, xs = np.mgrid[0:n * SS, 0:n * SS].astype(np.float64)
    return (xs + 0.5) / SS, (ys + 0.5) / SS


def seg_dist(x, y, a, b):
    ax, ay = a
    bx, by = b
    vx, vy = bx - ax, by - ay
    t = np.clip(((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy + 1e-12), 0, 1)
    return np.hypot(x - (ax + t * vx), y - (ay + t * vy))


def stroke(x, y, pts, width, closed=False):
    d = np.full(x.shape, 1e9)
    segs = list(zip(pts[:-1], pts[1:]))
    if closed:
        segs.append((pts[-1], pts[0]))
    for a, b in segs:
        d = np.minimum(d, seg_dist(x, y, a, b))
    return d <= width / 2.0


def bezier(p0, p1, p2, n=48):
    t = np.linspace(0, 1, n)[:, None]
    p0, p1, p2 = map(np.array, (p0, p1, p2))
    return [tuple(p) for p in ((1 - t) ** 2 * p0 + 2 * (1 - t) * t * p1 + t ** 2 * p2)]


def finish(mask, n):
    a = mask.reshape(n, SS, n, SS).mean(axis=(1, 3))
    out = np.zeros((n, n, 4), np.uint8)
    out[..., :3] = 255
    out[..., 3] = (np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)
    return out


def chevron_down():
    n = 24
    x, y = canvas(n)
    return n, stroke(x, y, [(5, 8.5), (12, 15.5), (19, 8.5)], 2.4) | \
        (np.hypot(x - 5, y - 8.5) <= 1.2) | (np.hypot(x - 19, y - 8.5) <= 1.2)


def chevron_right():
    n = 24
    x, y = canvas(n)
    return n, stroke(x, y, [(8.5, 5), (15.5, 12), (8.5, 19)], 2.4) | \
        (np.hypot(x - 8.5, y - 5) <= 1.2) | (np.hypot(x - 8.5, y - 19) <= 1.2)


def check():
    n = 24
    x, y = canvas(n)
    return n, stroke(x, y, [(4.5, 12.5), (9.5, 17.5), (19.5, 6.5)], 2.6) | \
        (np.hypot(x - 4.5, y - 12.5) <= 1.3) | (np.hypot(x - 19.5, y - 6.5) <= 1.3)


def sun():
    n = 32
    x, y = canvas(n)
    c = 16.0
    m = np.abs(np.hypot(x - c, y - c) - 5.6) <= 0.95
    for k in range(8):
        a = k * np.pi / 4
        p0 = (c + 9.0 * np.cos(a), c + 9.0 * np.sin(a))
        p1 = (c + 12.6 * np.cos(a), c + 12.6 * np.sin(a))
        m |= stroke(x, y, [p0, p1], 1.9)
        m |= np.hypot(x - p0[0], y - p0[1]) <= 0.95
        m |= np.hypot(x - p1[0], y - p1[1]) <= 0.95
    return n, m


def bell():
    n = 32
    x, y = canvas(n)
    pts = []
    for yy in np.linspace(8.0, 22.0, 20):
        hw = 2.6 + 8.2 * ((yy - 8.0) / 14.0) ** 0.75
        pts.append((16 - hw, yy))
    left = pts
    right = [(32 - px, py) for px, py in pts][::-1]
    outline = left + [(5.5, 24.0), (26.5, 24.0)] + right
    m = stroke(x, y, outline, 1.9, closed=True)
    m |= np.hypot(x - 16, y - 6.2) <= 1.7                         # knob
    m |= (np.hypot(x - 16, y - 26.4) <= 2.2) & (y >= 25.6)        # clapper
    return n, m


def moon():
    n = 32
    x, y = canvas(n)
    big = np.hypot(x - 15.5, y - 16.5) <= 11.0
    cut = np.hypot(x - 21.5, y - 11.5) <= 9.2
    return n, big & ~cut



def circle(x, y, cx, cy, r):
    return np.hypot(x - cx, y - cy) <= r


def ring(x, y, cx, cy, r, w):
    return np.abs(np.hypot(x - cx, y - cy) - r) <= w / 2.0


def icon_hex():
    n = 32
    x, y = canvas(n)
    m = np.zeros(x.shape, bool)
    for k in range(12):
        a = k * np.pi / 6 - np.pi / 2
        m |= circle(x, y, 16 + 11 * np.cos(a), 16 + 11 * np.sin(a), 1.7 if k % 3 else 2.4)
    return n, m


def icon_tap():
    n = 32
    x, y = canvas(n)
    m = circle(x, y, 11, 21, 3.0)
    for r in (7.5, 12.5):
        ang = np.arctan2(21 - y, x - 11)
        m |= ring(x, y, 11, 21, r, 1.9) & (ang > 0.15) & (ang < 1.45)
    return n, m


def icon_plane():
    n = 32
    x, y = canvas(n)
    pts = [(16, 3), (18, 12), (29, 19), (29, 22), (18, 19), (17.5, 26), (21, 28.5), (21, 30),
           (16, 29), (11, 30), (11, 28.5), (14.5, 26), (14, 19), (3, 22), (3, 19), (14, 12)]
    return n, stroke(x, y, pts, 1.8, closed=True)


def icon_mountain():
    n = 32
    x, y = canvas(n)
    m = stroke(x, y, [(2.5, 26), (12, 8), (17, 16), (21, 11), (29.5, 26)], 1.9)
    m |= stroke(x, y, [(2.5, 26), (29.5, 26)], 1.9)
    m |= stroke(x, y, [(9.5, 13), (12, 16), (14.5, 13.5)], 1.6)
    return n, m


def icon_radio():
    n = 32
    x, y = canvas(n)
    m = stroke(x, y, [(5, 12), (27, 12), (27, 27), (5, 27)], 1.9, closed=True)
    m |= stroke(x, y, [(9, 12), (22, 3.5)], 1.9)
    m |= ring(x, y, 12.5, 19.5, 4.2, 1.8)
    m |= stroke(x, y, [(20, 16.5), (24, 16.5)], 1.8) | stroke(x, y, [(20, 20), (24, 20)], 1.8) | stroke(x, y, [(20, 23.5), (24, 23.5)], 1.8)
    return n, m


def icon_flag():
    n = 32
    x, y = canvas(n)
    m = stroke(x, y, [(7, 3.5), (7, 29)], 2.0)
    pts = [(7, 5.5)] + bezier((7, 5.5), (13, 2.5), (19, 6.5), 20)[1:] + bezier((19, 6.5), (24, 9), (28, 6.5), 20)[1:]
    pts += [(28, 17.5)] + bezier((28, 17.5), (24, 20), (19, 17), 20)[1:] + bezier((19, 17), (13, 14), (7, 17), 20)[1:]
    m |= stroke(x, y, pts, 1.9, closed=True)
    return n, m


def icon_phrases():
    n = 32
    x, y = canvas(n)
    pts = [(5, 6), (27, 6), (27, 21), (14, 21), (8, 27), (8, 21), (5, 21)]
    m = stroke(x, y, pts, 1.9, closed=True)
    for cx in (11, 16, 21):
        m |= circle(x, y, cx, 13.5, 1.5)
    return n, m


def icon_morse():
    n = 32
    x, y = canvas(n)
    m = circle(x, y, 6, 16, 2.4) | circle(x, y, 26, 16, 2.4)
    m |= stroke(x, y, [(11.5, 16), (20.5, 16)], 4.2)
    m |= circle(x, y, 11.5, 16, 2.1) | circle(x, y, 20.5, 16, 2.1)
    return n, m


def icon_backspace():
    n = 32
    x, y = canvas(n)
    m = stroke(x, y, [(11, 7), (28, 7), (28, 25), (11, 25), (3.5, 16)], 1.9, closed=True)
    m |= stroke(x, y, [(15, 11.5), (23, 20.5)], 1.9) | stroke(x, y, [(23, 11.5), (15, 20.5)], 1.9)
    return n, m


def icon_play():
    n = 32
    x, y = canvas(n)
    return n, stroke(x, y, [(9, 5.5), (26, 16), (9, 26.5)], 2.2, closed=True) | \
        _fill_tri(x, y, (9, 5.5), (26, 16), (9, 26.5))


def _fill_tri(x, y, a, b, c):
    def sign(p1, p2):
        return (x - p2[0]) * (p1[1] - p2[1]) - (p1[0] - p2[0]) * (y - p2[1])
    d1, d2, d3 = sign(a, b), sign(b, c), sign(c, a)
    neg = (d1 < 0) | (d2 < 0) | (d3 < 0)
    pos = (d1 > 0) | (d2 > 0) | (d3 > 0)
    return ~(neg & pos)


def icon_stop():
    n = 32
    x, y = canvas(n)
    return n, (x >= 7) & (x <= 25) & (y >= 7) & (y <= 25)


def icon_chevron_left():
    n = 24
    x, y = canvas(n)
    return n, stroke(x, y, [(15.5, 5), (8.5, 12), (15.5, 19)], 2.4) | \
        circle(x, y, 15.5, 5, 1.2) | circle(x, y, 15.5, 19, 1.2)


def icon_close():
    n = 24
    x, y = canvas(n)
    return n, stroke(x, y, [(6, 6), (18, 18)], 2.4) | stroke(x, y, [(18, 6), (6, 18)], 2.4)


def icon_refresh():
    n = 32
    x, y = canvas(n)
    ang = np.arctan2(y - 16, x - 16)
    m = ring(x, y, 9.5, 16, 0, 0) if False else (np.abs(np.hypot(x - 16, y - 16) - 9.5) <= 1.0) & ~((ang > -0.9) & (ang < 0.1))
    m |= stroke(x, y, [(25.5, 6), (25.5, 13), (18.5, 13)], 1.9)
    return n, m


ICONS = {
    "chevron_down": chevron_down,
    "chevron_right": chevron_right,
    "chevron_left": icon_chevron_left,
    "check": check,
    "close": icon_close,
    "sun": sun,
    "bell": bell,
    "moon": moon,
    "sec_hex": icon_hex,
    "sec_tap": icon_tap,
    "sec_ground": icon_plane,
    "sec_alpine": icon_mountain,
    "sec_spell": icon_radio,
    "sec_flags": icon_flag,
    "sec_phrases": icon_phrases,
    "sec_morse": icon_morse,
    "backspace": icon_backspace,
    "play": icon_play,
    "stop": icon_stop,
    "refresh": icon_refresh,
}


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    dst = os.path.join(root, "assets", "icons")
    os.makedirs(dst, exist_ok=True)
    for name, fn in ICONS.items():
        n, mask = fn()
        arr = finish(mask.astype(np.float64), n)
        Image.fromarray(arr, "RGBA").save(os.path.join(dst, name + ".png"), optimize=True)
        print("wrote", name, n)


if __name__ == "__main__":
    sys.exit(main())
