"""Render the layered companion artwork and its character-facing compact desk."""
import math
from pathlib import Path
import xml.etree.ElementTree as ET

import gi
gi.require_version('Rsvg', '2.0')
from gi.repository import Rsvg
from PIL import Image
import draw_ghost as desk_art
from draw import KEY_ROWS, make

SCALE = .56

def key_bounds(cell):
    if cell == 56:
        return 88, 182, 67, 4.1
    row, column = divmod(cell, 14)
    depth = 4 - row
    units = KEY_ROWS[row]
    step = (154 + depth * 3.5) / sum(units)
    return (44 - depth * 1.9 + sum(units[column + 1:]) * step, 182 + depth * 5.65,
            units[column] * step - 1.45, 4.05)

def touch_bounds(cell):
    x, y, w, h = key_bounds(cell)
    return 150 + (x - 150)*SCALE, 174 + (y - 174)*SCALE, w*SCALE, h*SCALE

def compact(c, paint, *args):
    c.ctx.translate(150, 174)
    c.ctx.scale(SCALE, SCALE)
    c.ctx.translate(-150, -174)
    paint(c, *args)

def layers(theme):
    source = ET.parse(Path(__file__).parent / theme / 'character.svg').getroot()
    ns = '{http://www.w3.org/2000/svg}'
    images = {}
    for layer in source.findall(ns+'g'):
        root = ET.Element(source.tag, source.attrib)
        root.extend([source.find(ns+'defs'), layer])
        pixbuf = Rsvg.Handle.new_from_data(ET.tostring(root)).get_pixbuf()
        data = pixbuf.get_pixels()
        layer_image = Image.frombytes('RGBA', (pixbuf.get_width(), pixbuf.get_height()), data,
                                      'raw', 'RGBA', pixbuf.get_rowstride())
        images[layer.attrib['id']] = layer_image.resize((300,254), Image.Resampling.LANCZOS)
    return images

def sprites(theme):
    images = layers(theme)
    eyes = images.pop('eyes')
    images.update({'eyes_'+pose: eyes for pose in ('open','left','right')})
    # Close the eyes against the same collar-relative pivot during sleep.
    box = eyes.getbbox()
    closed = eyes.crop(box).resize((box[2]-box[0], 3), Image.Resampling.LANCZOS)
    sleep = Image.new('RGBA', eyes.size)
    sleep.alpha_composite(closed, (box[0], (box[1]+box[3])//2))
    images['eyes_sleep'] = images['eyes_blink'] = sleep
    original_key = desk_art.key
    original_bounds = desk_art.key_bounds
    def rotated(c, cell, active=False, layout='us'):
        x,y,w,h = key_bounds(cell)
        c.ctx.save()
        c.ctx.translate(2*x+w, 2*y+h)
        c.ctx.rotate(math.pi)
        original_key(c, cell, active, layout)
        c.ctx.restore()
    try:
        desk_art.key_bounds = key_bounds
        desk_art.key = rotated
        for layout, name in [('us','desk'),('ara','desk_ar')]:
            images[name] = make(compact,desk_art.desk,layout)
        for i in range(57):
            images[f'key_{i}'] = make(compact,rotated,i,True)
    finally:
        desk_art.key,desk_art.key_bounds = original_key,original_bounds
    for state,button in [('idle',0),('active',0),('left',1),('right',2),('both',3)]:
        images['mouse_'+state] = make(compact,desk_art.mouse,state!='idle',button)
    images['zzz'] = make(desk_art.dream)
    return images

def icon(images, output):
    portrait = Image.new('RGBA',(300,254))
    for layer in ('back','body','sleeves','head','eyes_open'):
        portrait.alpha_composite(images[layer])
    portrait = portrait.crop(portrait.getbbox())
    portrait = portrait.resize((round(portrait.width*235/portrait.height),235),Image.Resampling.LANCZOS)
    canvas = Image.new('RGBA',(256,256))
    canvas.alpha_composite(portrait,((256-portrait.width)//2,10))
    canvas.save(output)
