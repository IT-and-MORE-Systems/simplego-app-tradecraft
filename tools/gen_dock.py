#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
"""Draw the images of the host Dock mock exactly as the Dock reference says
(template release 1, sections 2 and 3). The Dock belongs to the host; these
images exist only so that the PC screenshots of the App show the real look.

    python tools/gen_dock.py SPACE_GROTESK_VARIABLE_TTF

Writes assets/dock/*.png and assets/dock/stats.json (the measured values that
the report compares with the reference). The only text is the word GO, set in
Space Grotesk 700 (SIL OFL 1.1, licence in assets/dock/OFL-SpaceGrotesk.txt).
All pictures are drawn at the real size, 1 u = 1 px (480 px wide screen);
supersampled drawing is only used to get clean edges.
"""
import json
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

SS = 8                       # supersampling for the edges
GOLD = (0xD4, 0xAF, 0x37)
LIGHT = (0xFF, 0xF3, 0xC4)
GROUND = (0x06, 0x07, 0x0A)

# ---- the numbers of the reference -----------------------------------------------------
DOCK_W, DOCK_H = 480, 92
GO_D = 66
GO_RIM = 2.5
GO_GLOW_BLUR, GO_GLOW_ALPHA = 8, 0.22
HANDLE_W, HANDLE_H, HANDLE_R, HANDLE_BORDER = 68, 44, 22, 2
HANDLE_GLOW_BLUR, HANDLE_GLOW_ALPHA = 14, 0.28
CHEV_W, CHEV_H = 10, 18
STARS_PER_480x104 = 32


def over(dst, src):
    """straight-alpha 'over' of two float RGBA arrays (0..1)"""
    sa, da = src[..., 3:4], dst[..., 3:4]
    oa = sa + da * (1 - sa)
    rgb = np.where(oa > 0, (src[..., :3] * sa + dst[..., :3] * da * (1 - sa)) / np.maximum(oa, 1e-9), 0)
    return np.concatenate([rgb, oa], axis=-1)


def solid(shape, rgb, alpha):
    a = np.zeros(shape + (4,))
    a[..., :3] = np.array(rgb) / 255.0
    a[..., 3] = alpha
    return a


def blur(mask, sigma):
    im = Image.fromarray((np.clip(mask, 0, 1) * 255).astype(np.uint8), 'L').filter(ImageFilter.GaussianBlur(float(sigma)))
    return np.asarray(im).astype(np.float64) / 255.0


def downsample(a, n):
    h, w = a.shape[:2]
    return a.reshape(h // n, n, w // n, n).mean(axis=(1, 3))


def save(arr, path):
    out = (np.clip(arr, 0, 1) * 255 + 0.5).astype(np.uint8)
    Image.fromarray(out, 'RGBA').save(path, optimize=True)


def grid(w, h):
    ys, xs = np.mgrid[0:h * SS, 0:w * SS].astype(np.float64)
    return (xs + 0.5) / SS, (ys + 0.5) / SS


# ---- GO: disc with rim, gradient, glow --------------------------------------------------
def go_disc(out_dir):
    m = 24
    w = GO_D + 2 * m
    x, y = grid(w, w)
    cx = cy = w / 2.0
    d = np.hypot(x - cx, y - cy)
    outer = d <= GO_D / 2.0
    inner = d <= GO_D / 2.0 - GO_RIM
    cov_outer, cov_inner = downsample(outer.astype(np.float64), SS), downsample(inner.astype(np.float64), SS)
    # fill: radial-gradient(120% 140% at 50% 0%, #2A2416, #0F0F11 70%) over the padding box
    pad = GO_D - 2 * GO_RIM
    px, py = x - (m + GO_RIM), y - (m + GO_RIM)
    t = np.sqrt(((px - pad / 2.0) / (1.2 * pad)) ** 2 + (py / (1.4 * pad)) ** 2) / 0.7
    t = np.clip(t, 0, 1)
    c0, c1 = np.array([0x2A, 0x24, 0x16]) / 255.0, np.array([0x0F, 0x0F, 0x11]) / 255.0
    fr = np.stack([downsample((1 - t) * c0[i] + t * c1[i], SS) for i in range(3)], axis=-1)
    img = np.zeros((w, w, 4))
    # glow: the blurred outer disc, outside only
    glow = blur(cov_outer, GO_GLOW_BLUR / 2.0) * GO_GLOW_ALPHA * (1 - cov_outer)
    img = over(img, np.concatenate([np.tile(np.array(GOLD) / 255.0, (w, w, 1)), glow[..., None]], axis=-1))
    # the gold rim, then the fill over the inner disc
    img = over(img, np.concatenate([np.tile(np.array(GOLD) / 255.0, (w, w, 1)), cov_outer[..., None]], axis=-1))
    img = over(img, np.concatenate([fr, cov_inner[..., None]], axis=-1))
    save(img, os.path.join(out_dir, 'go_disc.png'))
    # the measured rim: pixels from the outer edge to the fill along the top, at the centre column
    col = int(cx)
    rim_px = float(np.sum(cov_outer[:, col] - cov_inner[:, col]) / 2.0)      # both sides of the disc
    return {'go_image': w, 'go_margin': m, 'go_rim_measured': round(rim_px, 2)}


# ---- GO: the word ---------------------------------------------------------------------------
def go_label(out_dir, font_path):
    w = GO_D
    big = 8
    font = ImageFont.truetype(font_path, 20 * big)
    try:
        font.set_variation_by_axes([700])
    except Exception as e:                                  # noqa: BLE001
        raise SystemExit('the font needs a weight axis: %s' % e)
    # letters one by one with 3 u of letter spacing; centred by the drawn shape
    adv = []
    boxes = []
    x = 0.0
    for ch in 'GO':
        bb = font.getbbox(ch)
        boxes.append((x + bb[0], bb[1], x + bb[2], bb[3]))
        x += font.getlength(ch) + 3 * big
    left = min(b[0] for b in boxes)
    right = max(b[2] for b in boxes)
    top = min(b[1] for b in boxes)
    bottom = max(b[3] for b in boxes)
    ink_w, ink_h = (right - left) / big, (bottom - top) / big
    mask = Image.new('L', (w * big, w * big), 0)
    dr = ImageDraw.Draw(mask)
    ox = (w * big - (right - left)) / 2.0 - left
    oy = (w * big - (bottom - top)) / 2.0 - top
    x = 0.0
    for ch in 'GO':
        dr.text((ox + x, oy), ch, font=font, fill=255)
        x += font.getlength(ch) + 3 * big
    m = np.asarray(mask).astype(np.float64) / 255.0
    cov = downsample(m, big)
    glow = blur(cov, 6 / 2.0) * 0.45
    img = np.zeros((w, w, 4))
    img = over(img, np.concatenate([np.tile(np.array(GOLD) / 255.0, (w, w, 1)), glow[..., None]], axis=-1))
    img = over(img, np.concatenate([np.tile(np.array(LIGHT) / 255.0, (w, w, 1)), cov[..., None]], axis=-1))
    save(img, os.path.join(out_dir, 'go_label.png'))
    return {'go_word_ink_w': round(ink_w, 1), 'go_word_ink_h': round(ink_h, 1)}


# ---- chevrons --------------------------------------------------------------------------------
def chevron(out_dir):
    for name, pts in (('chev_l', [(8, 2), (2, 9), (8, 16)]), ('chev_r', [(2, 2), (8, 9), (2, 16)])):
        big = SS * 2
        im = Image.new('L', (CHEV_W * big, CHEV_H * big), 0)
        d = ImageDraw.Draw(im)
        sp = [(px * big, py * big) for px, py in pts]
        d.line(sp, fill=255, width=int(2.2 * big), joint='curve')
        for px, py in (sp[0], sp[-1]):                          # round caps
            r = 1.1 * big
            d.ellipse([px - r, py - r, px + r, py + r], fill=255)
        cov = downsample(np.asarray(im).astype(np.float64) / 255.0, big)
        img = np.concatenate([np.tile(np.array(LIGHT) / 255.0, (CHEV_H, CHEV_W, 1)), cov[..., None]], axis=-1)
        save(img, os.path.join(out_dir, name + '.png'))


# ---- side handle ----------------------------------------------------------------------------------
def handle(out_dir):
    m = 24
    w, h = HANDLE_W + 2 * m, HANDLE_H + 2 * m
    x, y = grid(w, h)

    def rr(x0, y0, x1, y1, r):                         # rounded rectangle, signed coverage
        qx = np.maximum(np.maximum(x0 + r - x, x - (x1 - r)), 0)
        qy = np.maximum(np.maximum(y0 + r - y, y - (y1 - r)), 0)
        return (np.hypot(qx, qy) <= r) & (x >= x0) & (x <= x1) & (y >= y0) & (y <= y1)
    outer = downsample(rr(m, m, m + HANDLE_W, m + HANDLE_H, HANDLE_R).astype(np.float64), SS)
    inner = downsample(rr(m + HANDLE_BORDER, m + HANDLE_BORDER, m + HANDLE_W - HANDLE_BORDER,
                          m + HANDLE_H - HANDLE_BORDER, HANDLE_R - HANDLE_BORDER).astype(np.float64), SS)
    ty = np.clip((y - (m + HANDLE_BORDER)) / (HANDLE_H - 2 * HANDLE_BORDER), 0, 1)
    c0, c1 = np.array([0x2A, 0x24, 0x16]) / 255.0, np.array([0x14, 0x12, 0x0C]) / 255.0
    fr = np.stack([downsample((1 - ty) * c0[i] + ty * c1[i], SS) for i in range(3)], axis=-1)
    gold = np.tile(np.array(GOLD) / 255.0, (h, w, 1))
    img = np.zeros((h, w, 4))
    glow = blur(outer, HANDLE_GLOW_BLUR / 2.0) * HANDLE_GLOW_ALPHA * (1 - outer)
    img = over(img, np.concatenate([gold, glow[..., None]], axis=-1))
    img = over(img, np.concatenate([gold, outer[..., None]], axis=-1))
    img = over(img, np.concatenate([fr, inner[..., None]], axis=-1))
    save(img, os.path.join(out_dir, 'handle_r.png'))             # the right handle: its inner edge is on the left
    save(img[:, ::-1], os.path.join(out_dir, 'handle_l.png'))
    return {'handle_image': [w, h], 'handle_margin': m}


# ---- icons: 24 u glyph in a 40 box (8 for the glow on every side) ------------------------------------
def icons(out_dir, root):
    for name in ('bell', 'moon'):
        src = Image.open(os.path.join(root, 'assets', 'icons', name + '.png')).convert('RGBA')
        a = src.getchannel('A').resize((24, 24), Image.LANCZOS)
        box = Image.new('L', (40, 40), 0)
        box.paste(a, (8, 8))
        cov = np.asarray(box).astype(np.float64) / 255.0
        glow = blur(cov, 3.0) * 0.55
        img = np.zeros((40, 40, 4))
        img = over(img, np.concatenate([np.tile(np.array(GOLD) / 255.0, (40, 40, 1)), glow[..., None]], axis=-1))
        img = over(img, np.concatenate([np.tile(np.array(LIGHT) / 255.0, (40, 40, 1)), cov[..., None]], axis=-1))
        save(img, os.path.join(out_dir, 'icon_%s.png' % name))


# ---- the starry sky ------------------------------------------------------------------------------------
def sky(out_dir):
    rng = np.random.RandomState(20261220)
    n = int(round(STARS_PER_480x104 * DOCK_W * DOCK_H / (480.0 * 104.0)))
    n_mid = int(round(n * 0.18))
    n_big = int(round(n * 0.07))
    n_small = n - n_mid - n_big
    sizes = (list(rng.uniform(0.7, 1.3, n_small)) + list(rng.uniform(1.4, 2.2, n_mid)) + list(rng.uniform(2.4, 3.2, n_big)))
    n_c = [int(round(n * p)) for p in (0.5, 0.3, 0.1)]
    n_c.append(n - sum(n_c))
    cols = ([(255, 255, 255)] * n_c[0] + [(0xD6, 0xE2, 0xFF)] * n_c[1] + [(0xBE, 0xD2, 0xFF)] * n_c[2] + [(0xFF, 0xEC, 0xC8)] * n_c[3])
    order = rng.permutation(n)
    cols = [cols[i] for i in order]
    alphas = rng.uniform(0.45, 0.98, n)
    xs = rng.uniform(0, DOCK_W, n)
    ys = rng.uniform(1, DOCK_H, n)
    img = solid((DOCK_H, DOCK_W), GROUND, 1.0)
    stars = []
    for i in range(n):
        s = float(sizes[i])
        if s >= 2.4:                                           # the big ones get a glow of 2 x size, spread 0.4 x size
            pad = int(4 * s + 4)
            x0, y0 = int(xs[i]) - pad, int(ys[i]) - pad
            ww = 2 * pad + 1
            gx, gy = grid(ww, ww)
            d = np.hypot(gx - (xs[i] - x0), gy - (ys[i] - y0))
            disc = downsample((d <= s / 2.0 + 0.4 * s).astype(np.float64), SS)
            g = blur(disc, s) * 0.35
            patch = np.concatenate([np.tile(np.array(cols[i]) / 255.0, (ww, ww, 1)), g[..., None]], axis=-1)
            for yy in range(ww):
                for xx in range(ww):
                    px, py = x0 + xx, y0 + yy
                    if 0 <= px < DOCK_W and 0 <= py < DOCK_H:
                        img[py, px] = over(img[py:py + 1, px:px + 1], patch[yy:yy + 1, xx:xx + 1])[0, 0]
        pad = int(s) + 2
        x0, y0 = int(xs[i]) - pad, int(ys[i]) - pad
        ww = 2 * pad + 1
        gx, gy = grid(ww, ww)
        d = np.hypot(gx - (xs[i] - x0), gy - (ys[i] - y0))
        cov = downsample((d <= s / 2.0).astype(np.float64), SS) * alphas[i]
        patch = np.concatenate([np.tile(np.array(cols[i]) / 255.0, (ww, ww, 1)), cov[..., None]], axis=-1)
        for yy in range(ww):
            for xx in range(ww):
                px, py = x0 + xx, y0 + yy
                if 0 <= px < DOCK_W and 0 <= py < DOCK_H:
                    img[py, px] = over(img[py:py + 1, px:px + 1], patch[yy:yy + 1, xx:xx + 1])[0, 0]
        stars.append((s, cols[i], alphas[i]))
    save(img, os.path.join(out_dir, 'sky.png'))
    sizes_a = np.array([s[0] for s in stars])
    return {
        'stars': n,
        'stars_per_480x104': round(n * 104.0 * 480.0 / (DOCK_W * DOCK_H), 1),
        'share_small_0.7_1.3': round(float(np.mean((sizes_a >= 0.7) & (sizes_a <= 1.3))), 3),
        'share_mid_1.4_2.2': round(float(np.mean((sizes_a >= 1.4) & (sizes_a <= 2.2))), 3),
        'share_big_2.4_3.2': round(float(np.mean((sizes_a >= 2.4) & (sizes_a <= 3.2))), 3),
        'share_white': round(sum(1 for s in stars if s[1] == (255, 255, 255)) / n, 3),
        'share_D6E2FF': round(sum(1 for s in stars if s[1] == (0xD6, 0xE2, 0xFF)) / n, 3),
        'share_BED2FF': round(sum(1 for s in stars if s[1] == (0xBE, 0xD2, 0xFF)) / n, 3),
        'share_FFECC8': round(sum(1 for s in stars if s[1] == (0xFF, 0xEC, 0xC8)) / n, 3),
        'alpha_min': round(float(min(s[2] for s in stars)), 2),
        'alpha_max': round(float(max(s[2] for s in stars)), 2),
        'size_min': round(float(sizes_a.min()), 2),
        'size_max': round(float(sizes_a.max()), 2),
    }


def main():
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        return 2
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_dir = os.path.join(root, 'assets', 'dock')
    os.makedirs(out_dir, exist_ok=True)
    stats = {}
    stats.update(go_disc(out_dir))
    stats.update(go_label(out_dir, sys.argv[1]))
    chevron(out_dir)
    stats.update(handle(out_dir))
    icons(out_dir, root)
    stats.update(sky(out_dir))
    with open(os.path.join(out_dir, 'stats.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(stats, f, indent=1)
    print(json.dumps(stats, indent=1))
    return 0


if __name__ == '__main__':
    sys.exit(main())
