#!/usr/bin/env python3
"""Export the original cropped sprites and app icon for the GNOME extension."""

import argparse
import json
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'art'))
from draw import MOUSE_X, MOUSE_Y, REACH_STEPS, TAP_STEPS, icon, key_bounds, sprites


def export(destination, theme):
    if theme == 'companions':
        from studio_art import sprites as studio_sprites, touch_bounds, icon as theme_icon
        def theme_sprites():
            base = studio_sprites('ghost')
            for name, image in studio_sprites('hornet').items():
                if name in ('back', 'body', 'sleeves', 'head') or name.startswith('eyes_'):
                    base['hornet_' + name] = image
            return base
    elif theme == 'miku':
        from draw_miku import icon as theme_icon, sprites as theme_sprites
    elif theme in ('ghost', 'hornet'):
        from studio_art import icon as theme_icon, sprites as studio_sprites, touch_bounds
        theme_sprites = lambda: studio_sprites(theme)
    else:
        theme_icon, theme_sprites = icon, sprites
    images = theme_sprites()
    directory = destination / 'sprites'
    directory.mkdir(parents=True, exist_ok=True)
    positions = {}
    for name, image in images.items():
        bounds = image.getbbox()
        positions[name] = bounds[:2]
        image.crop(bounds).save(directory / f'{name}.png')
    animation = dict(tapSteps=TAP_STEPS, reachSteps=REACH_STEPS, mouseX=MOUSE_X, mouseY=MOUSE_Y)
    if theme == 'miku':
        animation['backFollowsHead'] = True
    elif theme in ('ghost', 'hornet', 'companions'):
        animation['keys'] = [touch_bounds(cell) for cell in range(57)]
    (destination / 'sprites.js').write_text(
        f'export const animation = {json.dumps(animation)};\n'
        f'export const sprites = {json.dumps(positions, indent=4)};\n', encoding='ascii')

    if theme != 'miso':
        theme_icon(images, destination / f'{theme}-desktop.png')
    else:
        ico = destination / 'miso-desktop.ico'
        icon(images, ico)
        with Image.open(ico) as artwork:
            artwork.save(destination / 'miso-desktop.png')
        ico.unlink()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--theme', choices=('miso', 'miku', 'ghost', 'hornet', 'companions'), default='miso')
    args = parser.parse_args()
    export(args.destination, args.theme)
