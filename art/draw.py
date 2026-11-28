#!/usr/bin/env python3
"""Draw Miso's original artwork and export cropped premultiplied BGRA sprites."""

import io
import re
import sys
from pathlib import Path

import cairo
from PIL import Image

WIDTH, HEIGHT = 300, 254
SUBPIXELS = 2
REACH_STEPS = 10
TAP_STEPS = 4
MOUSE_X = 4
MOUSE_Y = 2
INK = '#4c3834'
BROWN = '#775049'
CREAM = '#ffedcc'
FUR = '#f5ac65'
GOLD = '#ffca83'
DARK = '#d77c51'
GREEN = '#5e9684'
MINT = '#8ec0a5'
LICHEN = '#d8e6c8'


class Canvas:
    def __init__(self, palette=None):
        self.palette = palette if palette is not None else {}
        self.surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, WIDTH * SUBPIXELS, HEIGHT * SUBPIXELS)
        self.ctx = cairo.Context(self.surface)
        self.ctx.scale(SUBPIXELS, SUBPIXELS)
        self.ctx.set_line_cap(cairo.LINE_CAP_ROUND)
        self.ctx.set_line_join(cairo.LINE_JOIN_ROUND)

    def paint(self, fill=None, stroke=None, width=2):
        if fill:
            self.color(fill)
            self.ctx.fill_preserve() if stroke else self.ctx.fill()
        if stroke:
            self.color(stroke)
            self.ctx.set_line_width(width)
            self.ctx.stroke()

    def color(self, color):
        color = self.palette.get(color, color)
        channels = [int(color[i:i + 2], 16) / 255 for i in range(1, len(color), 2)]
        self.ctx.set_source_rgba(*channels) if len(channels) == 4 else self.ctx.set_source_rgb(*channels)

    def path(self, spec, fill=None, stroke=None, width=2):
        tokens = iter(re.findall(r'[MLCQZ]|-?\d+(?:\.\d+)?', spec))
        self.ctx.new_path()
        for token in tokens:
            def coords(count):
                return [float(next(tokens)) for _ in range(count)]

            if token == 'M':
                self.ctx.move_to(*coords(2))
            elif token == 'L':
                self.ctx.line_to(*coords(2))
            elif token == 'C':
                self.ctx.curve_to(*coords(6))
            elif token == 'Q':
                x0, y0 = self.ctx.get_current_point()
                x1, y1, x2, y2 = coords(4)
                self.ctx.curve_to((x0 + 2*x1)/3, (y0 + 2*y1)/3,
                                  (x2 + 2*x1)/3, (y2 + 2*y1)/3, x2, y2)
            else:
                self.ctx.close_path()
        self.paint(fill, stroke, width)

    def ellipse(self, x, y, rx, ry, fill, stroke=None, width=2):
        self.ctx.new_path()
        self.ctx.save()
        self.ctx.translate(x, y)
        self.ctx.scale(rx, ry)
        self.ctx.arc(0, 0, 1, 0, 6.283185307)
        self.ctx.restore()
        self.paint(fill, stroke, width)

    def panel(self, x, y, w, h, r, fill, stroke=None, width=2):
        self.path(f'M{x+r} {y} L{x+w-r} {y} Q{x+w} {y} {x+w} {y+r} '
                  f'L{x+w} {y+h-r} Q{x+w} {y+h} {x+w-r} {y+h} '
                  f'L{x+r} {y+h} Q{x} {y+h} {x} {y+h-r} '
                  f'L{x} {y+r} Q{x} {y} {x+r} {y} Z', fill, stroke, width)

    def image(self, scale=1):
        buffer = io.BytesIO()
        self.surface.write_to_png(buffer)
        buffer.seek(0)
        return Image.open(buffer).convert('RGBA').resize((WIDTH * scale, HEIGHT * scale), Image.Resampling.LANCZOS)


def tail(c, asleep=False):
    if asleep:
        c.path('M111 173 C83 178 50 177 30 165 C17 158 18 144 30 143 '
               'C40 142 48 151 62 150 C76 150 88 144 102 144 Z', FUR, INK, 3.4)
        c.path('M31 144 C22 145 22 156 29 160 C36 165 41 165 48 167 '
               'C45 161 46 156 49 153 C40 151 39 145 31 144 Z', CREAM)
        return
    c.path('M104 163 C77 167 48 167 32 150 C20 137 19 121 25 109 '
           'C28 102 34 99 40 102 C46 104 46 112 44 117 C41 123 45 133 53 137 '
           'C67 147 82 143 103 137 Z', FUR, INK, 3.4)
    c.path('M34 103 C26 106 23 117 24 125 Q33 121 43 124 C42 120 44 117 45 112 '
           'C45 104 40 101 34 103 Z', CREAM)
    c.path('M48 135 Q45 140 42 144 M60 141 Q57 148 56 153', stroke=DARK, width=3.1)


def body(c):
    c.path('M77 179 C77 152 91 128 117 125 L155 125 C178 128 194 148 195 177 '
           'Q183 192 138 192 Q92 191 77 179 Z', FUR, INK, 2.8)
    c.path('M113 171 Q117 153 136 152 Q151 152 156 174 L153 186 L119 186 Z', CREAM)
    c.path('M96 142 Q133 154 176 141 L179 152 Q136 169 96 153 Z', GREEN, INK, 1.8)
    c.path('M128 154 Q137 151 145 155 L143 166 L136 163 L130 168 Z', MINT, GREEN, 1.6)
    c.ellipse(137, 156, 4.4, 3.5, '#c4e0bc', GREEN, 1.3)


def workbench(c):
    c.ellipse(151, 224, 131, 14, '#4c383429')
    c.path('M33 178 L263 178 L282 210 L280 222 Q277 230 265 230 L33 230 '
           'Q20 230 18 221 L18 210 Z', '#b88171', INK, 2.8)
    c.path('M41 174 L256 174 Q263 174 268 182 L282 207 Q289 219 275 220 '
           'L28 220 Q14 220 18 211 L32 183 Q35 174 41 174 Z', '#ebba9f', INK, 2.8)
    c.path('M30 217 L271 217', stroke='#f8cfb2', width=1.6)
    c.path('M43 178 L195 178 Q202 178 205 184 L215 205 Q219 214 211 215 '
           'L35 215 Q27 215 30 207 L36 184 Q38 178 43 178 Z', '#577a70', INK, 2)
    c.path('M36 211 Q35 208 37 203 L42 184 Q44 181 49 181 L194 181 Q198 181 200 185 '
           'L208 205 Q210 210 205 211 Z', '#81a89a')
    for cell in range(57):
        key(c, cell)
    c.path('M220 183 Q240 178 254 183 Q258 185 260 189 L271 208 Q274 213 266 214 '
           'L223 214 Q217 214 217 208 L216 189 Q216 185 220 183 Z', '#d1928c', '#bc8077', 1.4)
    c.ellipse(264, 208, 2.2, 1.9, '#f5c0a5')


KEY_ROWS = (
    (1,) * 13 + (1.5,),
    (1.45,) + (1,) * 12 + (1.15,),
    (1.65,) + (1,) * 12 + (1.6,),
    (1.85,) + (1,) * 11 + (1.7, 1),
)


def key_bounds(cell):
    if cell == 56:
        return 91, 205.5, 70, 4.1
    row, column = divmod(cell, 14)
    units = KEY_ROWS[row]
    scale = (154 + row * 3.5) / sum(units)
    x = 44 - row * 1.9 + sum(units[:column]) * scale
    return x, 182 + row * 5.65, units[column] * scale - 1.45, 4.05


def key(c, cell, active=False):
    x, y, w, h = key_bounds(cell)
    accent = cell != 56 and cell % 14 in (0, 13)
    c.panel(x, y + 0.95, w, h, 1.45, '#c9874b' if active else '#5d887c')
    c.panel(x, y, w, h, 1.3, '#ffb657' if active else '#c9e3cf' if accent else '#fff2d8')
    if active or cell == 56:
        c.path(f'M{x+2} {y+1.2} L{x+w-2} {y+1.2}',
               stroke='#fff3bf' if active else '#fff9ea', width=0.95)


def mouse(c, active=False, button=0):
    c.path('M232 190 C241 187 251 191 254 198 Q260 208 250 210 L235 210 '
           'Q225 209 226 203 L227 196 Q228 191 232 190 Z', '#426359', INK, 2.1)
    c.path('M233 190 Q246 187 252 196 L254 199 Q256 204 249 205 L233 205 '
           'Q227 204 228 199 Q228 192 233 190 Z', '#c9dbc0' if active else '#91b5a1', INK, 1.65)
    c.path('M239 190 Q241 193 242 197 M230 198 Q239 196 250 197', stroke='#53796e', width=1.25)
    if button & 1:
        c.path('M233 191 Q236 190 238 190 L240 195 L230 196 Q230 193 233 191 Z', '#f9d88c')
    if button & 2:
        c.path('M242 190 Q248 190 251 196 L244 195 Z', '#f9d88c')
    c.ellipse(241, 195, 1.7, 2.5, '#fff3b5' if active else GREEN)


def head(c):
    c.path('M76 92 C72 76 71 55 76 43 Q79 36 87 40 Q105 45 117 61 '
           'Q139 56 158 61 Q172 45 191 40 Q200 37 202 47 Q207 67 202 92 '
           'C219 111 210 137 188 147 Q165 158 139 157 Q110 158 88 148 '
           'C65 139 61 111 76 92 Z', FUR, INK, 2.9)
    c.path('M83 49 Q97 51 109 64 Q94 69 82 81 Q79 61 83 49 Z', '#efa49b')
    c.path('M194 49 Q198 60 195 81 Q184 70 168 64 Q183 52 194 49 Z', '#efa49b')
    c.path('M82 97 C100 75 121 68 141 68 C169 67 191 80 202 98 '
           'Q215 116 200 135 Q184 154 139 154 Q92 154 77 133 Q67 116 82 97 Z', GOLD)
    c.path('M74 120 C78 111 94 109 108 114 Q121 119 131 110 Q138 105 147 112 '
           'Q153 119 170 114 Q194 108 204 119 C200 140 176 154 139 154 '
           'Q89 154 74 120 Z', CREAM)
    c.path('M118 62 Q121 72 126 75 M138 60 Q138 67 139 72 M159 62 Q156 71 152 75',
           stroke=DARK, width=3.1)
    c.path('M77 99 L87 103 M201 99 L191 103', stroke=DARK, width=3.2)
    c.ellipse(99, 118.5, 7.8, 4.0, '#efa090')
    c.ellipse(179, 118.5, 7.8, 4.0, '#efa090')
    c.path('M76 119 L88 121 M80 126 L90 126 M202 119 L190 121 M198 126 L188 126',
           stroke='#ae8070', width=1.3)
    c.path('M134 116 Q139 113 144 116 Q145 119 139 122 Q133 119 134 116 Z', '#b36c6d', INK, 1.1)
    c.path('M139 122 Q137 129 130 126 M139 122 Q142 129 148 126', stroke=INK, width=1.5)


def eyes(c, pose='open'):
    if pose == 'sleep':
        c.path('M101 105 Q111 111 120 103 M157 103 Q166 111 176 104', stroke=INK, width=2.9)
    elif pose == 'blink':
        c.path('M102 106 Q111 101 121 106 M157 106 Q167 101 176 106', stroke=INK, width=2.9)
    else:
        look = {'open': 0, 'left': -3, 'right': 3}[pose]
        for x in (110, 168):
            c.ellipse(x+look, 101.8, 8, 10.7, INK)
            c.ellipse(x+look, 105.2, 4.9, 5.3, '#765146')
            c.ellipse(x+look-2.15, 98.1, 2.55, 2.8, '#fff9ec')
            c.ellipse(x+look+2.7, 105.6, 1.05, 1.1, '#ffe0aa')


REST_X = {'left': 104, 'right': 174}
REST_Y = 172


def paw(c, side, x, y):
    shoulder = REST_X[side]
    stretch = max(-10, min(10, (x - shoulder) / 6))
    # The edges begin inside the torso. The fill closes across the shoulder,
    # while the outline stays open so there is no seam at the root.
    c.path(f'M{shoulder-10} 156 C{shoulder-11} {166+stretch/2} {x-13} {y-9+stretch} {x-12} {y-1} '
           f'C{x-12} {y+5} {x-8} {y+8} {x} {y+8} '
           f'C{x+8} {y+8} {x+13} {y+4} {x+12} {y-2} '
           f'C{x+12} {y-10-stretch} {shoulder+11} {163-stretch/2} {shoulder+10} 156', FUR, INK, 2.15)
    c.path(f'M{x-10.5} {y} Q{x-6} {y-4} {x} {y-3} Q{x+8} {y-4} {x+10.4} {y} '
           f'Q{x+10.6} {y+7} {x} {y+7} Q{x-10.5} {y+6} {x-10.5} {y} Z', CREAM)
    c.path(f'M{x-4.3} {y+3} L{x-4.5} {y+5.1} M{x+1.5} {y+3.4} L{x+1.5} {y+5.7}',
           stroke='#c89176', width=1)


def paw_reach(c, side, target_x, target_y, progress, lift, draw_paw):
    eased = progress * progress * (3 - 2 * progress)
    x = REST_X[side] + (target_x - REST_X[side]) * eased
    y = REST_Y + (target_y - REST_Y) * eased - lift * 4 * eased * (1 - eased)
    draw_paw(c, side, x, y)


def typing_paw(c, cell, step, draw_paw):
    x, y, w, h = key_bounds(cell)
    side = 'right' if cell != 56 and cell % 14 >= (7 if cell < 14 else 6) else 'left'
    paw_reach(c, side, x + w / 2, y + h / 2 - 8, step / TAP_STEPS, 3.5, draw_paw)


def mouse_paw(c, draw_paw, step, dx=0, dy=0):
    paw_reach(c, 'right', 243 + dx, 189 + dy, step / REACH_STEPS, 4.5, draw_paw)


def sleepy(c):
    c.path('M224 88 L237 88 L225 101 L238 101', stroke=INK, width=5)
    c.path('M224 88 L237 88 L225 101 L238 101', stroke=LICHEN, width=2.45)
    c.path('M250 62 L270 62 L251 82 L270 82', stroke=INK, width=5.5)
    c.path('M250 62 L270 62 L251 82 L270 82', stroke=LICHEN, width=2.8)


def make(draw, *arguments, palette=None, scale=1):
    canvas = Canvas(palette)
    draw(canvas, *arguments)
    return canvas.image(scale)


def workstation_sprites():
    return {
        'desk': make(workbench),
        'mouse_idle': make(mouse), 'mouse_active': make(mouse, True),
        'mouse_left': make(mouse, True, 1), 'mouse_right': make(mouse, True, 2),
        'mouse_both': make(mouse, True, 3),
        **{f'key_{n}': make(key, n, True) for n in range(57)},
        'zzz': make(sleepy),
    }


def arm_sprites(draw_paw, make_image=make):
    return {
        **{f'paw_{side}_rest': make_image(draw_paw, side, x, REST_Y) for side, x in REST_X.items()},
        'paw_left_sleep': make_image(draw_paw, 'left', 98, 175),
        'paw_right_sleep': make_image(draw_paw, 'right', 180, 175),
        **{f'paw_key_{cell}_{step}': make_image(typing_paw, cell, step, draw_paw)
           for cell in range(57) for step in range(1, TAP_STEPS + 1)},
        **{f'paw_mouse_reach_{step}': make_image(mouse_paw, draw_paw, step) for step in range(1, REACH_STEPS)},
        **{f'paw_mouse_{dx+MOUSE_X}_{dy+MOUSE_Y}': make_image(mouse_paw, draw_paw, REACH_STEPS, dx, dy)
           for dy in range(-MOUSE_Y, MOUSE_Y + 1) for dx in range(-MOUSE_X, MOUSE_X + 1)},
    }


def cat_sprites(make_image=make):
    return {
        'tail_awake': make_image(tail), 'tail_asleep': make_image(tail, True), 'body': make_image(body),
        'head': make_image(head), 'eyes_open': make_image(eyes), 'eyes_blink': make_image(eyes, 'blink'),
        'eyes_left': make_image(eyes, 'left'), 'eyes_right': make_image(eyes, 'right'),
        'eyes_sleep': make_image(eyes, 'sleep'),
        **arm_sprites(paw, make_image),
    }


def sprites():
    return {**workstation_sprites(), **cat_sprites()}


def write_sprite_pixels(f, bitmap, name):
    rows = []
    pixels = bitmap.load()
    for y in range(bitmap.height):
        row = []
        x = 0
        while x < bitmap.width:
            if pixels[x, y][3] == 0:
                x += 1
                continue
            start = x
            while x < bitmap.width and pixels[x, y][3] != 0:
                r, g, b, a = pixels[x, y]
                row.append(f'0x{a:02x}{(r*a+127)//255:02x}{(g*a+127)//255:02x}{(b*a+127)//255:02x}')
                x += 1
            rows.extend((str(start), str(x-start), *row))
            row.clear()
        rows.append('65535')
    f.write(f'static const uint32_t {name}_pixels[] = {{\n')
    for start in range(0, len(rows), 12):
        f.write('    ' + ', '.join(rows[start:start+12]) + ',\n')
    f.write('};\n')


def write_header(images, output, coats=(), gaze=None):
    with output.open('w', encoding='ascii') as f:
        f.write('/* Generated by art/draw.py. */\n')
        f.write(f'_Static_assert(MISO_TAP_STEPS == {TAP_STEPS} && MISO_REACH_STEPS == {REACH_STEPS} && '
                f'MISO_MOUSE_X == {MOUSE_X} && MISO_MOUSE_Y == {MOUSE_Y}, "Miso artwork dimensions");\n')
        for name, layer in images.items():
            bounds = layer.getbbox()
            bitmap = layer.crop(bounds)
            write_sprite_pixels(f, bitmap, name)
            variants = []
            for index, coat in enumerate(coats, start=1):
                if name not in coat:
                    continue
                variant = f'{name}_coat_{index}'
                replacement = coat[name]
                if replacement.getbbox() != bounds:
                    raise ValueError(f'Coat altered sprite bounds: {name}')
                write_sprite_pixels(f, replacement.crop(bounds), variant)
                variants.append(f'{variant}_pixels')
            declaration = f'.x = {bounds[0]}, .y = {bounds[1]}, .height = {bitmap.height}, .data = {name}_pixels'
            if variants:
                declaration += ', .coats = {' + ', '.join(variants) + '}'
            if not name.startswith('key_'):
                f.write(f'static const Sprite {name} = {{ {declaration} }};\n')
        f.write('static const Sprite key_sprites[] = {\n')
        for n in range(57):
            bounds = images[f'key_{n}'].getbbox()
            f.write(f'    {{ .x = {bounds[0]}, .y = {bounds[1]}, '
                    f'.height = {bounds[3]-bounds[1]}, .data = key_{n}_pixels }},\n')
        f.write('};\n')
        f.write('static const Sprite *const typing_paws[][MISO_TAP_STEPS] = {\n')
        for cell in range(57):
            entries = ', '.join(f'&paw_key_{cell}_{step}' for step in range(1, TAP_STEPS + 1))
            f.write(f'    {{ {entries} }},\n')
        f.write('};\n')
        f.write('static const Sprite *const reaching_paws[] = {\n')
        for step in range(1, REACH_STEPS):
            f.write(f'    &paw_mouse_reach_{step},\n')
        f.write('};\n')
        f.write('static const Sprite *const mouse_paws[][2 * MISO_MOUSE_X + 1] = {\n')
        for dy in range(2 * MOUSE_Y + 1):
            entries = ', '.join(f'&paw_mouse_{dx}_{dy}' for dx in range(2 * MOUSE_X + 1))
            f.write(f'    {{ {entries} }},\n')
        f.write('};\n')
        if gaze is not None:
            gaze_x, gaze_y = gaze
            f.write(f'_Static_assert(MISO_GAZE_X == {gaze_x} && MISO_GAZE_Y == {gaze_y}, "Gaze sprite dimensions");\n')
            f.write('static const Sprite *const gaze_eyes[][2 * MISO_GAZE_X + 1] = {\n')
            for dy in range(2 * gaze_y + 1):
                entries = ', '.join(f'&gaze_{dx}_{dy}' for dx in range(2 * gaze_x + 1))
                f.write(f'    {{ {entries} }},\n')
            f.write('};\n')


def preview(images, output):
    canvas = Image.new('RGB', (952, 310), '#edf0e6')
    poses = [
        (('tail_awake', 'body', 'desk', 'mouse_idle', 'paw_left_rest', 'paw_right_rest', 'head', 'eyes_open'), 8),
        (('tail_awake', 'body', 'desk', 'key_30', 'mouse_left', f'paw_key_30_{TAP_STEPS}',
          f'paw_mouse_{MOUSE_X}_{MOUSE_Y}', 'head', 'eyes_right'), 326),
        (('tail_asleep', 'body', 'desk', 'mouse_idle', 'paw_left_sleep', 'paw_right_sleep', 'head', 'eyes_sleep', 'zzz'), 644),
    ]
    for parts, x in poses:
        pet = Image.new('RGBA', (WIDTH, HEIGHT))
        for part in parts:
            pet.alpha_composite(images[part], (0, 0))
        canvas.paste(pet, (x, 27), pet)
    canvas.save(output)


def icon(images, output):
    head_image = Image.alpha_composite(images['head'], images['eyes_open']).crop((62, 26, 215, 160))
    full = Image.new('RGBA', (256, 256))
    full.alpha_composite(head_image.resize((228, 200), Image.Resampling.LANCZOS), (14, 28))
    full.save(output, sizes=[(16, 16), (32, 32), (48, 48), (256, 256)])


if __name__ == '__main__':
    images = sprites()
    write_header(images, Path(sys.argv[1]))
    if len(sys.argv) > 2:
        preview(images, Path(sys.argv[2]))
    if len(sys.argv) > 3:
        icon(images, Path(sys.argv[3]))
