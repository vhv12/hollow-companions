#!/usr/bin/env python3
"""Build the portable x64 application with MinGW-w64 on Linux.
Artwork uses Pycairo, Pillow with Raqm, fontconfig, Noto Sans and Noto Sans Arabic.
Run python3 build_windows.py ghost from the project root.
"""
from pathlib import Path
import os
import subprocess
import sys
import unicodedata
import zipfile

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BUILD = ROOT / 'build' / 'companions-windows'
VERSION = '2.0.0'
sys.path.insert(0, str(ROOT / 'art'))
sys.path.insert(0, str(ROOT / 'fedora'))
from studio_art import icon, sprites as studio_sprites, touch_bounds


def label_font(family, size):
    file = subprocess.check_output(['fc-match', '-f', '%{file}', family + ':style=Bold'], text=True)
    font = ImageFont.truetype(file, size)
    try:
        if b'Bold' in font.get_variation_names():
            font.set_variation_by_name('Bold')
    except OSError:
        pass  # A static Bold face already has the requested weight.
    return font


def label_tiles(scale):
    # Keep the two keyboard layouts readable even without Arabic font fallback in GDI+.
    # These are rendered glyphs, including the shaped two-letter lam-alef sequences.
    arabic = '،؛؟٠١٢٣٤٥٦٧٨٩٪٫٬ٰ' + ''.join(chr(i) for i in range(0x621, 0x63b))
    arabic += ''.join(chr(i) for i in range(0x640, 0x654))
    strings = set(arabic + ''.join(chr(i) for i in range(33, 127)) + '‘’«»')
    strings.update(('لا', 'لأ', 'لإ', 'لآ', 'ﻻ', 'ﻷ', 'ﻹ', 'ﻵ'))
    resolution = 4
    arabic_font = label_font('Noto Sans Arabic', 15 * resolution)
    latin_font = label_font('Noto Sans', 14 * resolution)
    for text in sorted(strings):
        label = unicodedata.normalize('NFKC', text)
        rtl = any('؀' <= ch <= 'ۿ' for ch in label)
        if unicodedata.combining(label[0]):
            label = '◌' + label
        font = arabic_font if rtl else latin_font
        direction = 'rtl' if rtl else 'ltr'
        box = font.getbbox(label, direction=direction)
        bitmap = Image.new('RGBA', (box[2] - box[0], box[3] - box[1]))
        ImageDraw.Draw(bitmap).text((-box[0], -box[1]), label, font=font, direction=direction, fill='#edfaf7')
        bitmap = bitmap.crop(bitmap.getbbox())
        ratio = min(scale / resolution, 20 * scale / bitmap.width, 17 * scale / bitmap.height)
        bitmap = bitmap.resize((max(1, round(bitmap.width * ratio)), max(1, round(bitmap.height * ratio))),
                               Image.Resampling.LANCZOS)
        yield text, bitmap


def export_art():
    scale = 1
    sprites = studio_sprites('ghost')
    for name, image in studio_sprites('hornet').items():
        if name in ('head', 'body', 'sleeves', 'back') or name.startswith('eyes_'):
            sprites['hornet_' + name] = image
    tiles = []
    for name, image in sprites.items():
        box = image.getbbox()
        tiles.append((name, image.crop(box), box[0] / scale, box[1] / scale))
    labels = []
    for text, bitmap in label_tiles(scale):
        name = 'glyph_' + '_'.join(f'{ord(ch):04x}' for ch in text)
        tiles.append((name, bitmap, 0., 0.))
        labels.append((text, name))
    x = y = tallest = 0
    width = 1024
    entries = []
    for name, tile, left, top in tiles:
        if x + tile.width + 6 > width:
            y += tallest + 6
            x = tallest = 0
        entries.append((name, tile, x + 3, y + 3, left, top))
        x += tile.width + 6
        tallest = max(tallest, tile.height)
    atlas = Image.new('RGBA', (width, y + tallest + 6))
    with (BUILD / 'art.hpp').open('w', encoding='ascii') as f:
        f.write('// Generated from the shared Ghost artwork.\n#pragma once\nnamespace art {\n')
        f.write('struct Tile { int x, y, width, height; float left, top; };\n')
        for name, tile, x, y, left, top in entries:
            atlas.paste(tile, (x, y))
            f.write(f'constexpr Tile {name} = {{{x}, {y}, {tile.width}, {tile.height}, '
                    f'{left:.1f}f, {top:.1f}f}};\n')
        f.write('constexpr Tile keys[] = {' + ', '.join(f'key_{i}' for i in range(57)) + '};\n')
        f.write('struct Letter { const wchar_t *text; Tile tile; };\nconstexpr Letter letters[] = {\n')
        for text, name in labels:
            # Hex escapes keep the generated header independent of the source code page.
            escaped = ''.join(f'\\x{ord(c):04x}' for c in text)
            f.write(f'    {{L"{escaped}", {name}}},\n')
        f.write(f'}};\nconstexpr float scale = {scale};\n}}\n')
    with (BUILD / 'centers.hpp').open('w', encoding='ascii') as f:
        f.write('#pragma once\n#include "scene.hpp"\nconstexpr Vec2 keyCenters[] = {\n')
        for i in range(57):
            x, y, w, h = touch_bounds(i)
            f.write(f'    {{{x+w/2:.5f}f, {y+h/2:.5f}f}},\n')
        f.write('};\n')
    atlas.save(BUILD / 'atlas.png', optimize=True)
    icon(sprites, BUILD / 'portrait.png')
    with Image.open(BUILD / 'portrait.png') as portrait:
        portrait.save(BUILD / 'Ghost.ico', sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)])


def build():
    BUILD.mkdir(parents=True, exist_ok=True)
    export_art()
    prefix = os.environ.get('MINGW_PREFIX', 'x86_64-w64-mingw32-')

    def run(*args):
        subprocess.run(args, cwd=BUILD, check=True)

    flags = ['-O2', '-Wall', '-Wextra', '-Werror', '-D_WIN32_WINNT=0x0A00', '-DUNICODE', '-D_UNICODE',
             '-DNOMINMAX', '-I', str(BUILD), '-I', str(HERE)]
    run(prefix + 'windres', '-I', str(HERE), '-I', str(BUILD), '-i', HERE / 'Ghost.rc', '-o', 'resources.o')
    run(prefix + 'gcc', *flags, '-DGHOST_WINDOWS', '-std=c11', '-c', ROOT / 'src/main.c', '-o', 'overlay.o')
    units = ['scene', 'input', 'render']
    for unit in units:
        run(prefix + 'g++', *flags, '-std=c++17', '-c', HERE / (unit + '.cpp'), '-o', unit + '.o')
    run(prefix + 'g++', '-static', '-municode', '-mwindows', '-s', '-Wl,--no-insert-timestamp',
        '-Wl,--dynamicbase,--nxcompat,--high-entropy-va', '-o', 'HollowCompanions.exe', 'overlay.o',
        *(unit + '.o' for unit in units), 'resources.o', '-lgdiplus', '-lshlwapi', '-lole32',
        '-loleaut32', '-luuid', '-lgdi32', '-luser32', '-ladvapi32')
    out = ROOT / f'Hollow-Companions-Windows-x64-{VERSION}.zip'
    with zipfile.ZipFile(out.with_suffix('.zip.tmp'), 'w', zipfile.ZIP_DEFLATED) as package:
        package.write(BUILD / 'HollowCompanions.exe', 'HollowCompanions.exe')
        for src in [HERE / 'README.txt', ROOT / 'fedora/companions/ATTRIBUTION.txt', ROOT / 'LICENSE']:
            package.writestr(src.name, src.read_text().replace('\n', '\r\n').encode('utf-8-sig'))
    out.with_suffix('.zip.tmp').replace(out)
    print(out)


if __name__ == '__main__':
    build()
