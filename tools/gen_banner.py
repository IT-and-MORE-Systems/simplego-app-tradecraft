#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
"""The README banner: the hex ring and the title on the App's dark background.

    python tools/gen_banner.py FONT_DIR        (Inter-SemiBold.ttf, Inter-Medium.ttf)
"""
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont


def main():
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    fdir = sys.argv[1]
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    S = 2
    W, H = 1280 * S, 320 * S
    img = Image.new('RGBA', (W, H), (10, 10, 11, 255))
    d = ImageDraw.Draw(img)
    fb = ImageFont.truetype(os.path.join(fdir, 'Inter-SemiBold.ttf'), 74 * S)
    fm = ImageFont.truetype(os.path.join(fdir, 'Inter-Medium.ttf'), 30 * S)
    fs = ImageFont.truetype(os.path.join(fdir, 'Inter-SemiBold.ttf'), 22 * S)
    fc = ImageFont.truetype(os.path.join(fdir, 'Inter-SemiBold.ttf'), 30 * S)
    cx, cy, R, r = 1030 * S, 160 * S, 112 * S, 30 * S
    lit = 5
    for i in range(16):
        a = -math.pi / 2 + i * math.pi / 8
        x, y = cx + R * math.cos(a), cy + R * math.sin(a)
        on = i == lit
        if on:
            for k in range(6, 0, -1):
                g = Image.new('RGBA', (W, H), (0, 0, 0, 0))
                ImageDraw.Draw(g).ellipse([x - r - k * 5 * S, y - r - k * 5 * S, x + r + k * 5 * S, y + r + k * 5 * S],
                                          fill=(212, 175, 55, 14))
                img.alpha_composite(g)
            d = ImageDraw.Draw(img)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(212, 175, 55) if on else (22, 22, 24),
                  outline=(255, 243, 196) if on else (42, 42, 46), width=2 * S)
        t = '%X' % i
        tw = d.textlength(t, font=fc)
        d.text((x - tw / 2, y - 21 * S), t, font=fc, fill=(10, 10, 11) if on else (242, 242, 242))
    d.text((70 * S, 62 * S), 'SimpleGo', font=fb, fill=(242, 242, 242, 255))
    d.text((70 * S, 140 * S), 'Tradecraft', font=fb, fill=(234, 203, 107, 255))
    d.text((72 * S, 238 * S), 'Signals that work without a network.', font=fm, fill=(156, 156, 163, 255))
    d.text((72 * S, 34 * S), 'APP FOR SIMPLEGO DEVICES', font=fs, fill=(212, 175, 55, 255))
    # a Morse "TC" (- -.-.) as a quiet line under the title
    x = 72 * S
    for ch in '- -.-.':
        if ch == ' ':
            x += 14 * S
        elif ch == '-':
            d.rounded_rectangle([x, 300 * S, x + 36 * S, 308 * S], radius=4 * S, fill=(212, 175, 55))
            x += 46 * S
        else:
            d.ellipse([x, 300 * S, x + 8 * S, 308 * S], fill=(212, 175, 55))
            x += 18 * S
    out = os.path.join(root, '.github', 'assets', 'simplego_tradecraft_banner.png')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    img.convert('RGB').resize((W // S, H // S), Image.LANCZOS).save(out, optimize=True)
    print('wrote', out)
    return 0


if __name__ == '__main__':
    sys.exit(main())
