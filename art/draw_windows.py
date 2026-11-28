"""Export the Windows artwork and its alternate coats."""

import sys
from functools import partial
from pathlib import Path

from PIL import Image

from draw import CREAM, DARK, FUR, GOLD, INK, HEIGHT, WIDTH, cat_sprites, icon, make, workstation_sprites, write_header

GAZE_X = 3
GAZE_Y = 2
ASH = {
    FUR: '#8896a3', GOLD: '#afbfc9', CREAM: '#f4ecdf', DARK: '#607584',
    INK: '#3d3d48', '#edc583': '#c3dbdd', '#b68144': '#75a2a8', '#f0ce7d': '#bee0dd',
    '#ae8070': '#887d83', '#efa090': '#ea9da4', '#c89176': '#a08b84',
}
MOCHA = {
    FUR: '#8f6657', GOLD: '#b58b75', CREAM: '#f9e7ce', DARK: '#684841',
    INK: '#403234', '#edc583': '#d8deb3', '#b68144': '#839d67', '#f0ce7d': '#c7d6a1',
    '#ae8070': '#a47a70', '#efa090': '#e59897', '#c89176': '#b38276',
}


def gazing_eyes(c, dx, dy):
    for x in (110, 168):
        y = 101.5
        c.ellipse(x, y, 9.2, 10.6, '#edc583', INK, 1.7)
        c.ctx.save()
        c.ellipse(x, y, 8.5, 10.0, None)
        c.ctx.clip()
        iris_x = x + 1.05 * dx
        iris_y = y + 1.2 * dy
        c.ellipse(iris_x, iris_y, 6.2, 8.25, '#b68144')
        c.ellipse(iris_x, iris_y + 2.75, 4.6, 4.7, '#f0ce7d')
        c.ellipse(iris_x, iris_y - 0.7, 3.1, 5.7, INK)
        c.ellipse(iris_x - 2.05, iris_y - 3.15, 1.65, 1.9, '#fff9e9')
        c.ellipse(iris_x + 2.7, iris_y + 2.95, 0.82, 0.9, '#fff9e9')
        c.ctx.restore()
        c.path(f'M{x-9} {y-1} Q{x-9.3} {y-7.7} {x-3.2} {y-10.2}', stroke=INK, width=1.2)


def coat_sprites(palette=None):
    make_image = partial(make, palette=palette)
    art = cat_sprites(make_image)
    art.update({
        f'gaze_{x+GAZE_X}_{y+GAZE_Y}': make_image(gazing_eyes, x, y)
        for y in range(-GAZE_Y, GAZE_Y + 1)
        for x in range(-GAZE_X, GAZE_X + 1)
    })
    art['eyes_open'] = art[f'gaze_{GAZE_X}_{GAZE_Y}']
    return art


def preview(station, choices, output):
    canvas = Image.new('RGBA', (900, 263), '#edf0e6')
    poses = [
        ('mouse_idle', 'paw_left_rest', 'paw_right_rest', 'gaze_3_2'),
        ('mouse_left', 'paw_key_30_4', 'paw_mouse_4_2', 'gaze_5_3'),
        ('mouse_idle', 'paw_key_33_4', 'paw_key_35_4', 'gaze_2_3'),
    ]
    for n, (art, pose) in enumerate(zip(choices, poses)):
        frame = Image.new('RGBA', (WIDTH, HEIGHT))
        for layer in ('tail_awake', 'body', 'desk', *pose[:3], 'head', pose[3]):
            frame.alpha_composite(art[layer] if layer in art else station[layer])
        canvas.alpha_composite(frame, (n * WIDTH, 2))
    canvas.convert('RGB').save(output)


def main():
    station = workstation_sprites()
    orange = coat_sprites()
    variants = (coat_sprites(ASH), coat_sprites(MOCHA))
    write_header({**station, **orange}, Path(sys.argv[1]), variants, (GAZE_X, GAZE_Y))
    preview(station, (orange, *variants), Path(sys.argv[2]))
    icon(orange, Path(sys.argv[3]))


if __name__ == '__main__':
    main()
