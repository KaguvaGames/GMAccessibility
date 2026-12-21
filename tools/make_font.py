"""Bakes the demo's font resource, fnt_ac_demo: Latin with accents, Greek and Cyrillic, in one size that the demo draws smaller. From Google's
Noto Sans (SIL Open Font License, tools/assets/OFL.txt), which it downloads. Needs Pillow and fontTools.

    python tools/make_font.py <folder for the download>        then: python tools/gen_demo_yy.py
"""
import os, sys, urllib.request
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME, PIXELS, ASCENT, HEIGHT, SIDE = 'fnt_ac_demo', 28, 29, 38, 1020
SOURCES = [('latin.ttf', 'https://raw.githubusercontent.com/google/fonts/main/ofl/notosans/NotoSans%5Bwdth,wght%5D.ttf')]
want = set(range(0x20, 0x7f)) | set(range(0xa0, 0x180)) | set(range(0x384, 0x3cf)) | set(range(0x400, 0x460)) | {0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2026, 0x20ac}

folder = sys.argv[1]
fonts = []
for name, url in SOURCES:
    path = os.path.join(folder, name)
    if not os.path.exists(path):
        urllib.request.urlretrieve(url, path)
    font = ImageFont.truetype(path, PIXELS)
    font.set_variation_by_axes([400 if a['name'] in (b'Weight', 'Weight') else a['default'] for a in font.get_variation_axes()])
    fonts.append((TTFont(path).getBestCmap(), font, name))

im = Image.new('L', (SIDE, SIDE), 0)
draw = ImageDraw.Draw(im)
x = y = 1
rows = []
for c in sorted(want):
    found = next((f for f in fonts if c in f[0]), None)
    if not found:
        continue
    font, ch = found[1], chr(c)
    left, _t, right, _b = font.getbbox(ch, anchor='ls')
    w = max(1, right - left)
    if x + w + 2 > SIDE:
        x, y = 1, y + HEIGHT + 1
    assert y + HEIGHT < SIDE, 'too many letters for one page'
    cell = Image.new('L', (w, HEIGHT), 0)
    ImageDraw.Draw(cell).text((-left, ASCENT), ch, font=font, fill=255, anchor='ls')
    im.paste(cell, (x, y))
    # only as high as its ink: below it, a scaled picture would show the next row's accents. The line's height is the highest letter's
    ink = cell.getbbox()
    high = HEIGHT if c == 0x7c else min(HEIGHT, ink[3] + 1) if ink else 1
    rows.append('    "%d":{"character":%d,"h":%d,"offset":%d,"shift":%d,"w":%d,"x":%d,"y":%d,},' % (c, c, high, left, round(font.getlength(ch)), w, x, y))
    x += w + 2  # a game that scales its picture would show the neighbour's edge
im = im.crop((0, 0, SIDE, min(SIDE, y + HEIGHT + 2)))
out = Image.new('LA', im.size, (255, 0))
out.putalpha(im)
out = out.convert('RGBA')
folder = os.path.join(ROOT, 'source', 'GMAccessibility_gml', 'fonts', NAME)
os.makedirs(folder, exist_ok=True)
out.save(os.path.join(folder, NAME + '.png'), optimize=True)
with open(os.path.join(folder, NAME + '.yy'), 'w', newline='\n', encoding='utf-8') as f:
    f.write('''{
  "$GMFont":"",
  "%%Name":"%(name)s",
  "AntiAlias":1,
  "applyKerning":0,
  "ascender":%(asc)d,
  "ascenderOffset":0,
  "bold":false,
  "canGenerateBitmap":false,
  "charset":0,
  "first":0,
  "fontName":"Noto Sans",
  "glyphOperations":0,
  "glyphs":{
%(rows)s
  },
  "hinting":0,
  "includeTTF":false,
  "interpreter":0,
  "italic":false,
  "kerningPairs":[],
  "last":0,
  "lineHeight":%(line)d,
  "maintainGms1Font":false,
  "name":"%(name)s",
  "parent":{
    "name":"Demo",
    "path":"folders/Demo.yy",
  },
  "pointRounding":0,
  "ranges":[
    {"lower":32,"upper":131071,},
  ],
  "regenerateBitmap":false,
  "resourceType":"GMFont",
  "resourceVersion":"2.0",
  "sampleText":"abcdef ABCDEF 0123456789",
  "sdfSpread":8,
  "size":%(points).1f,
  "styleName":"Regular",
  "textureGroupId":{
    "name":"Default",
    "path":"texturegroups/Default",
  },
  "TTFName":"",
  "usesSDF":false,
}''' % dict(name=NAME, asc=ASCENT, rows='\n'.join(rows), line=HEIGHT, points=PIXELS * 0.75))
print(len(rows), 'letters,', im.size, os.path.getsize(os.path.join(folder, NAME + '.png')) // 1024, 'KB')
