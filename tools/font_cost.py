#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (c) 2026 IT and More Systems (SimpleGo)
"""Measure what a script costs in flash: generate the phrase font for every
script with lv_font_conv (4 bpp, no compression, no kerning, only the glyphs
the 15 phrases of its languages use) and add up what the C file puts into
flash (bitmap bytes, glyph table, character map).

    python tools/font_cost.py LV_FONT_CONV OUTPUT_MD [SCRIPT=FONT_FILE ...]

Scripts without a font of their own are measured with a font of similar
design if given (only for sizing; nothing of it is kept or shipped).
"""
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZE = 44

# script -> (display name, shaping need, shipped font family)
SCRIPTS = [
    ('Latin', 'Latin, Latin Extended (Vietnamese needs the stacked marks as precomposed letters)', 'none', 'Inter SemiBold (OFL)'),
    ('Greek', 'Greek', 'none', 'Inter SemiBold (OFL)'),
    ('Cyrillic', 'Cyrillic', 'none', 'Inter SemiBold (OFL)'),
    ('Arabic', 'Arabic and Persian', 'contextual forms and right to left (LVGL has both built in)', 'Noto Sans Arabic Bold (OFL)'),
    ('Hebrew', 'Hebrew', 'right to left only (LVGL built in)', 'Noto Sans Hebrew Bold (OFL)'),
    ('Han', 'Chinese (Simplified)', 'none', 'Noto Sans CJK SC / Noto Sans SC (OFL)'),
    ('Japanese', 'Japanese (kanji and kana)', 'none', 'Noto Sans JP (OFL)'),
    ('Hangul', 'Korean', 'none (syllable blocks are single code points)', 'Noto Sans KR (OFL)'),
    ('Devanagari', 'Hindi', 'conjuncts and vowel signs need an Indic shaping engine (LVGL has none): pre-shaped phrase images instead', 'Noto Sans Devanagari (OFL)'),
    ('Thai', 'Thai', 'vowel and tone marks need mark positioning (LVGL has none): pre-shaped phrase images instead', 'Noto Sans Thai (OFL)'),
]


def glyph_cost(c_path):
    s = open(c_path, encoding='utf-8').read()
    m = re.search(r'glyph_bitmap\[\] = \{(.*?)\};', s, re.S)
    bitmap = len(re.findall(r'0x[0-9a-fA-F]{1,2}\b', m.group(1))) if m else 0
    m = re.search(r'glyph_dsc\[\] = \{(.*?)\};', s, re.S)
    glyphs = max(0, len(re.findall(r'\{\.bitmap_index', m.group(1))) - 1) if m else 0
    return bitmap, glyphs


def main():
    if len(sys.argv) < 3:
        print(__doc__, file=sys.stderr)
        return 2
    conv, out_md = sys.argv[1], sys.argv[2]
    fonts = dict(a.split('=', 1) for a in sys.argv[3:])
    data = json.load(open(os.path.join(ROOT, 'data', 'phrases.json'), encoding='utf-8'))
    rows = []
    for script, langs_txt, shaping, family in SCRIPTS:
        langs = [l for l in data['languages'] if l['script'] == script]
        chars = set('.?!, ')
        for l in langs:
            for t in l['phrases'].values():
                chars.update(t)
        chars.discard('\n')
        if script == 'Arabic':      # LVGL shapes first: only the shaped characters are drawn
            with open(os.path.join(ROOT, 'data', 'arabic_forms.txt'), encoding='utf-8') as ff:
                chars = set(chr(int(x, 16)) for x in ff.read().splitlines() if x and not x.startswith('#')) | set(' .?!,')
        measured = ''
        bitmap = glyphs = None
        if script in fonts:
            with tempfile.TemporaryDirectory() as td:
                dst = os.path.join(td, 'f.c')
                subprocess.run([conv, '--bpp', '4', '--size', str(SIZE), '--no-compress', '--no-kerning', '--format', 'lvgl',
                                '--lv-include', 'lvgl.h', '--lv-font-name', 'x', '--font', fonts[script],
                                '--symbols', ''.join(sorted(chars)), '-o', dst], check=True, shell=(os.name == 'nt'))
                bitmap, glyphs = glyph_cost(dst)
            measured = os.path.basename(fonts[script])
        rows.append((script, langs_txt, [l['code'] for l in langs], len(chars), bitmap, glyphs, shaping, family, measured))
    with open(out_md, 'w', encoding='utf-8', newline='\n') as f:
        f.write('| Script | Languages | Glyphs used | Flash at %d px (KB) | Measured with | Shaping | Font to ship |\n' % SIZE)
        f.write('|---|---|---|---|---|---|---|\n')
        for script, langs_txt, codes, nchars, bitmap, glyphs, shaping, family, measured in rows:
            if bitmap is None:
                cost = 'not measured'
            else:
                flash = bitmap + 8 * (glyphs + 1) + 2 * (glyphs + 1) + 64
                cost = '%.1f' % (flash / 1024.0)
            f.write('| %s | %s | %d | %s | %s | %s | %s |\n' % (
                script, ', '.join(codes) or '-', nchars, cost, measured or '-', shaping, family))
    print(open(out_md, encoding='utf-8').read())
    return 0


if __name__ == '__main__':
    sys.exit(main())
