"""Hand-drawn layers for a personal Little Ghost desktop companion.

The Knight and Hollow Knight are characters and a setting by Team Cherry.
All paths here are drawn for this desk, in the shared 300 × 254 coordinate space.
"""

import io

import cairo
from PIL import Image

from draw import Canvas, key_bounds, make

INK = '#151725'
RIM = '#8394ad'
SOUL = '#c6f4f1'


def rgba(color):
    values = [int(color[i:i + 2], 16) / 255 for i in range(1, len(color), 2)]
    if len(values) == 3:
        values.append(1)
    return values


def shaded(c, shape, axis, colors, outline=None, width=2):
    gradient = cairo.LinearGradient(*axis)
    for stop, color in colors:
        gradient.add_color_stop_rgba(stop, *rgba(color))
    c.path(shape)
    c.ctx.set_source(gradient)
    c.ctx.fill_preserve()
    if outline:
        c.paint(stroke=outline, width=width)
    else:
        c.ctx.new_path()


def glow(c, x, y, radius, color):
    r, g, b, a = rgba(color)
    brush = cairo.RadialGradient(x, y, 0, x, y, radius)
    brush.add_color_stop_rgba(0, r, g, b, a)
    brush.add_color_stop_rgba(0.45, r, g, b, a * 0.36)
    brush.add_color_stop_rgba(1, r, g, b, 0)
    c.ctx.new_path()
    c.ctx.arc(x, y, radius, 0, 6.283185307)
    c.ctx.set_source(brush)
    c.ctx.fill()


def old_nail(c):
    # A worn nail slung across the back. The cloak hides its middle.
    c.ctx.save()
    c.ctx.translate(153, 144)
    c.ctx.rotate(-0.47)
    c.path('M-81 -1 L-50 -7 L41 -6 L45 0 L40 6 L-52 4 Z', '#929eaf', INK, 2)
    c.path('M-79 -1 L-49 -4 L39 -4 L41 -1 L-51 0 Z', '#dbdee0')
    c.path('M-48 -1 L-40 1 L-37 -2 M28 -4 L31 -2 L29 3', stroke='#526076', width=1)
    c.path('M40 -9 Q42 -12 45 -8 L47 -4 L69 -4 L73 -6 Q78 -6 78 -2 '
           'L78 3 Q77 6 73 6 L69 4 L46 4 L43 9 Q40 10 39 7 L41 2 Z', '#3c4358', INK, 2)
    for x in (49, 54, 59, 64):
        c.path(f'M{x} -3.8 L{x-2} 3.8', stroke='#9ba5b3', width=1.8)
    c.path('M72 -3 Q74 -4 76 -3 L76 1', stroke='#becbd0', width=1.4)
    c.ctx.restore()


def mantle_back(c, wind=0):
    old_nail(c)
    # Flex the tips, leaving the fabric pinned at both shoulders.
    c.path(f'M140 137 C103 134 86 138 75 {145-wind} '
           f'Q59 {154-wind*1.5} 42 {146-wind*2} Q49 {164-wind} 66 {165-wind} '
           f'L55 {171-wind} Q69 {179-wind} 86 170 Q83 177 77 181 '
           'Q105 184 126 160 L145 152 Z', '#3e4d67', INK, 2.4)
    c.path(f'M110 141 Q93 141 78 {150-wind} Q64 {160-wind*1.5} 48 {151-wind*2} '
           f'Q62 {166-wind} 81 {155-wind} Q96 148 110 148 Z', '#71809a')
    c.path(f'M62 {170-wind} Q80 {171-wind} 92 157', stroke='#67738e', width=1.25)
    c.path(f'M148 138 Q178 134 191 145 Q201 {155+wind} 220 {152+wind} '
           f'Q215 {164+wind} 202 {167+wind} L211 {171+wind} Q193 180 173 166 '
           'Q171 169 177 178 Q155 172 145 152 Z', '#36445e', INK, 2.3)
    c.path(f'M181 143 Q197 {162+wind} 215 {156+wind} Q200 {167+wind} 185 154 Z', '#617189')


def mantle(c):
    c.path('M111 135 Q135 125 164 134 Q180 144 187 166 L199 183 '
           'Q180 190 165 182 L154 192 L143 181 Q126 190 115 183 '
           'Q100 188 82 179 Q88 171 92 159 Q95 144 111 135 Z', INK, INK, 2.5)
    shaded(c, 'M111 136 Q137 126 164 136 Q178 141 183 158 Q189 173 198 180 '
           'Q182 184 166 170 Q168 178 174 185 Q155 182 145 165 '
           'Q145 178 150 187 Q133 184 126 171 Q124 176 119 183 '
           'Q110 180 107 169 Q99 178 83 179 Q90 169 93 156 Q96 141 111 136 Z',
           (103, 133, 157, 185), ((0, '#8895a9'), (0.36, '#5f728b'), (1, '#3b485f')), INK, 2.1)
    c.path('M106 148 Q103 161 94 171 Q104 167 113 157 M122 148 Q117 162 119 173 '
           'M149 148 Q151 158 160 168 M168 149 Q174 160 184 167', stroke='#99a6b6', width=1.5)
    c.path('M104 140 Q132 133 162 137 L175 143 Q160 151 139 153 '
           'Q116 153 101 146 Z', '#698098', INK, 1.7)
    c.path('M106 144 Q130 149 153 145 Q141 151 121 149', stroke='#a3b3bd', width=1.5)


def sleeves(c):
    # These folds overlap the upper arms as they emerge from beneath the cloak.
    for right in (False, True):
        c.ctx.save()
        if right:
            c.ctx.translate(278, 0)
            c.ctx.scale(-1, 1)
        shaded(c, 'M105 139 Q99 142 96 146 Q91 152 87 154 '
               'Q89 156 93 156 L91 159 Q99 158 104 151 Q109 145 113 144 Z',
               (99, 140, 102, 157), ((0, '#798da2'), (1, '#4f627c')), INK, 1.35)
        c.path('M106 143 Q102.2 151 94.6 154.7', stroke='#91a2b4', width=1.0)
        c.ctx.restore()


SHELL = ('M89 83 C81 72 76 57 79 42 C81 28 90 17 103 10 '
         'Q106 9 104 13 Q100 20 99 24 L104 21 Q107 19 106 23 '
         'C99 37 98 51 107 64 Q109 67 113 66 Q139 59 162 65 '
         'Q166 66 168 62 C176 49 174 36 168 26 L164 20 '
         'Q162 17 165 18 L171 21 Q170 16 166 10 Q165 7 168 8 '
         'C185 14 197 30 199 47 Q202 66 190 81 '
         'C199 90 202 101 201 113 C200 131 190 142 172 146 '
         'Q146 152 113 146 C93 143 82 133 79 119 Q75 99 89 83 Z')


def shell(c):
    shaded(c, SHELL, (91, 44, 174, 150),
           ((0, '#fffbee'), (0.47, '#f7f6ec'), (0.78, '#e7e9e8'), (1, '#bec8d4')), INK, 3)
    c.path('M84 54 Q83 33 98 19 Q89 34 89 48 Q89 68 99 77 Q91 71 87 63 Z', '#e1e4e4')
    c.path('M98 36 Q94 54 108 67 Q97 66 95 54 Q94 45 98 36 Z', '#c1ccd1')
    c.path('M171 13 Q190 30 191 47 Q192 64 181 78 Q196 69 196 49 Q197 29 178 17 Z', '#e3e6e5')
    c.path('M174 36 Q181 55 168 67 Q174 66 178 58 Q182 47 174 36 Z', '#faf8ef')
    c.path('M83 114 Q86 135 109 141 C135 148 160 146 176 141 Q193 136 197 121 '
           'Q194 137 175 143 C153 150 124 148 109 144 Q88 140 83 125 Z', '#b3bfcc')
    c.path('M89 93 Q97 78 116 74', stroke='#ffffffab', width=2.6)
    c.path('M119 73 Q126 71 130 71', stroke='#ffffff96', width=1.75)


def mask_eyes(c, pose='open'):
    # The openings have no pupils. Foreshorten them as the rigid mask turns.
    turn = {'left': -1, 'right': 1}.get(pose, 0)
    aperture = {'blink': 0.89, 'sleep': 0.76}.get(pose, 1)
    for center, radius, tilt, side in ((115.5, 14.8, -0.12, -1), (168, 13.5, 0.11, 1)):
        c.ctx.save()
        c.ctx.translate(center + turn * 1.0, 113 + (1 if pose == 'sleep' else 0))
        c.ctx.rotate(tilt)
        c.ctx.scale((radius / 14) * (1 - turn * side * 0.055), aperture)
        shape = ('M-13.8 2 C-15 -7 -10.5 -16.2 -2.3 -17.2 '
                 'C6 -18.2 12.7 -12.6 14 -4 C15.7 6 10.9 14.4 3 16.1 '
                 'C-5.7 18 -12.6 12.3 -13.8 2 Z')
        c.path('M-13.3 -2 C-13.3 -11.4 -8.4 -17.4 -1.5 -17.9 '
               'Q8.3 -19 12.6 -9', stroke='#b4bfc8', width=1.65)
        shaded(c, shape, (-3, -17, 2, 19), ((0, '#171a26'), (0.55, '#10121a'), (1, '#1c202c')))
        c.ctx.restore()


# Physical rows of the two layouts supplied with Ghost Desktop.
LEGENDS = {
    'us': ("`1234567890-=", 'QWERTYUIOP[]', "ASDFGHJKL;'", 'ZXCVBNM,./'),
    'ara': ('ذ1234567890-=', 'ضصثقفغعهخحجد', 'شسيبلاتنمكط', 'ئءؤرﻻىةوزظ'),
}


def key_legend(cell, layout):
    row, col = divmod(cell, 14)
    if row >= 4:
        return ''
    index = col - (row != 0)
    row_text = LEGENDS[layout][row]
    if 0 <= index < len(row_text):
        return row_text[index]
    return {13: '‹', 14: '⇥', 27: chr(92), 28: '⇪', 41: '↵', 42: '⇧', 54: '⇧'}.get(cell, '')


def key(c, cell, active=False, layout='us'):
    x, y, w, h = key_bounds(cell)
    accent = cell != 56 and cell % 14 in (0, 13)
    c.panel(x, y+0.85, w, h, 1.2, '#28536a' if active else '#192134')
    c.panel(x, y, w, h, 1.15, SOUL if active else '#8d9eae' if accent else '#c5ccd2')
    legend = '#4e6d84' if active else '#626f84'
    if cell == 56:
        c.path(f'M{x+18} {y+1.85} Q{x+w/2} {y+2.8} {x+w-18} {y+1.85}',
               stroke=legend, width=0.65)
    elif not active:
        text = key_legend(cell, layout)
        if text:
            c.ctx.save()
            c.ctx.select_font_face('Noto Sans Arabic' if layout == 'ara' else 'Noto Sans',
                                   cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
            c.ctx.set_font_size(3.6)
            box = c.ctx.text_extents(text)
            c.color(legend)
            c.ctx.move_to(x + (w - box.width) / 2 - box.x_bearing,
                          y + (h - box.height) / 2 - box.y_bearing)
            c.ctx.show_text(text)
            c.ctx.restore()
    if active:
        c.path(f'M{x+1.8} {y+0.7} L{x+w-1.8} {y+0.7}', stroke='#f2fffa', width=0.9)


def lamp(c):
    # A quiet pocket lantern on the back edge of the worktop.
    c.ellipse(40, 175, 10, 1.9, '#15172570')
    glow(c, 40, 158, 21, '#ffd19265')
    c.path('M34 149 Q32 140 38 137 Q45 135 47 142 Q48 146 45 149',
           stroke=INK, width=2.1)
    c.path('M35 144 Q35 138 40 138', stroke='#a4a6a8', width=1.2)
    shaded(c, 'M35 149 L45 149 Q49 154 48 163 Q48 169 44 171 L36 171 '
           'Q31 169 32 162 Q31 155 35 149 Z', (33, 153, 47, 168),
           ((0, '#839aaf'), (0.45, '#cbd2c2'), (1, '#737888')), INK, 1.7)
    glow(c, 40, 160.5, 8.2, '#ffd088eb')
    c.path('M38.8 160 Q35 158 35 156 Q38 156 39.9 159 Q40 156 43.4 155.7 '
           'Q43.1 158 41 160.2 Q43.4 159.1 44.4 161 Q42.8 162.4 41 162.1 '
           'Q39.5 165.6 38 163.6 Q37.3 162.5 38.8 160 Z', '#fff1bc')
    c.path('M34 150 Q40 151 46 150 L47 148 Q45 146.5 40 146 '
           'Q36 146 33 148 Z M33 169 Q40 171 47 169 L48 172 '
           'Q40 174 32 172 Z M35 173.2 L45 173.2 L47 175 L33 175 Z', '#536478', INK, 1.15)
    c.path('M34.5 165 Q33.3 159.7 35.4 154', stroke='#e4f1e8', width=1.05)


def desk(c, layout='us'):
    c.ellipse(151, 237, 125, 5.8, '#1114202a')
    for mirror in (False, True):
        c.ctx.save()
        if mirror:
            c.ctx.translate(301, 0)
            c.ctx.scale(-1, 1)
        c.path('M35 217 L54 218 Q46 222 47 227 Q49 231 54 229 '
               'Q54 235 47 235 Q41 234 41 229 Q39 236 33 238 L29 237 '
               'Q35 230 35 217 Z', '#49566e', INK, 1.8)
        c.path('M37 224 Q39 231 33 235', stroke=RIM, width=1.2)
        c.ctx.restore()
    shaded(c, 'M31 187 L264 187 L282 211 L280 219 Q279 225 269 226 '
           'Q214 224 168 229 L150 234 L132 229 Q86 224 32 226 '
           'Q20 225 18 218 L18 210 Z', (147, 197, 148, 232),
           ((0, '#637189'), (0.6, '#3f4d66'), (1, '#272f44')), INK, 2.65)
    shaded(c, 'M41 174 L255 174 Q263 174 268 182 L282 207 Q288 217 275 219 '
           'Q150 222 27 219 Q14 218 18.4 209.5 L32 182 Q35 174 41 174 Z',
           (74, 172, 91, 220), ((0, '#8c9bb0'), (0.52, '#6e809a'), (1, '#566780')),
           INK, 2.6)
    c.path('M31 216.4 Q148 219.1 272 216.4', stroke='#bcc6ce', width=1.35)
    c.path('M38 222 Q93 220.5 133 225 Q138 226 142 228 '
           'M263 222 Q208 220.5 167 225 Q162 226 158 228', stroke='#8b9aae', width=0.95)
    c.path('M150 221.7 Q152 225.2 155 226.2 Q152.4 227.1 150 230.6 '
           'Q147.8 227.2 145 226.2 Q148 225.2 150 221.7 Z', '#dce1da', '#65758b', 0.9)
    c.path('M45 178 L195 178 Q201 178 204 184 L214 204 Q220 214 210 215 '
           'L35 215 Q26 215 30 206 L36 184 Q38 178 45 178 Z', '#354158', '#293146', 1.8)
    c.path('M33.1 210.8 Q32.2 214 37 213.8 L210 213.8', stroke='#8798ad', width=1.1)
    for cell in range(57):
        key(c, cell, layout=layout)
    c.path('M222 182.7 Q242 178 253 183 Q257 185 260 190 L270 207.2 '
           'Q273 212.6 267 214.2 L224 214.3 Q218 214.2 217.3 208.5 '
           'L216.2 189 Q216.2 184.5 222 182.7 Z', '#56677e', '#44536a', 1.3)
    c.path('M219.5 197 Q217.7 185.3 224.5 184.4 M258 211.7 L266 211.7',
           stroke='#93a5b2', width=1.0)
    lamp(c)


def mouse(c, active=False, button=0):
    # The Knight sits at the back of the desk: the palm is nearest him and
    # the two button plates point towards the viewer. The wheel follows their seam.
    c.ctx.save()
    c.ctx.translate(239, 197)
    c.ctx.rotate(-0.15)
    c.ellipse(1, 11, 12.2, 4.3, '#20283879')
    shell = ('M0 -14.3 C7.4 -14.3 11.1 -9.7 11.1 -2.7 '
             'C11.1 2.1 10.4 9.1 8.4 12.2 Q6.9 14.5 0.5 14.7 '
             'Q-6.2 14.8 -8.5 12 C-10.7 8.6 -11.2 2.4 -11.1 -3 '
             'C-11 -10.2 -7 -14.2 0 -14.3 Z')
    c.ctx.translate(0, 1.3)
    c.path(shell, '#39475c', INK, 1.8)
    c.ctx.translate(0, -1.3)
    shaded(c, shell, (-8, -12, 7, 13),
           ((0, '#fcf8e9'), (0.5, '#d9dee1'), (1, '#a0acbc')), INK, 1.5)
    left = ('M-0.8 2.3 L-0.8 13.3 Q-5.9 13.4 -7.4 11.6 '
            'Q-9.2 9.1 -9.7 2 Q-5.8 3.4 -0.8 2.3 Z')
    right = ('M0.8 2.3 Q5.8 3.3 9.7 1.9 Q9.2 8.2 7.5 11.5 '
             'Q6.1 13.4 0.8 13.4 Z')
    c.path(left, '#98e8e4' if button & 1 else '#d3dce1')
    c.path(right, '#98e8e4' if button & 2 else '#c0cdda')
    c.path('M-10.1 1.4 Q-5.5 3 0 1.7 Q5.6 3 10.1 1.4 M0 1.7 L0 13.5',
           stroke='#525e71', width=1.05)
    c.panel(-1.95, 0.1, 3.9, 6.6, 1.65, '#303848', INK, 0.65)
    for y in (1.7, 3.3, 4.9):
        c.path(f'M-1 {y} L1 {y}', stroke=SOUL if active else '#b3bec8', width=0.65)
    c.path('M-8 -5.7 Q-7.6 -10.9 -2.5 -12.1', stroke='#fff9eb', width=1.1)
    c.ctx.restore()


def dream(c):
    # Three small floating SOUL motes in place of lettered sleep bubbles.
    for x, y, scale in ((208, 111, 0.55), (221, 97, 0.8), (232, 78, 1.08)):
        c.ctx.save()
        c.ctx.translate(x, y)
        c.ctx.scale(scale, scale)
        glow(c, 0, 0, 9, '#c0e9f0a6')
        c.path('M-3.8 0 Q-0.8 -1.1 0 -5 Q0.8 -1.1 3.8 0 '
               'Q1.3 1.2 0 4.5 Q-0.85 1.45 -3.8 0 Z', '#edf9ef', '#698399', 0.85)
        c.ctx.restore()


def sprites(make_layer=make):
    return {
        'tail_awake': make_layer(mantle_back), 'tail_asleep': make_layer(mantle_back, -2),
        'tail_breeze_1': make_layer(mantle_back, 1), 'tail_breeze_2': make_layer(mantle_back, 2),
        'body': make_layer(mantle), 'sleeves': make_layer(sleeves), 'head': make_layer(shell),
        'desk': make_layer(desk), 'desk_ar': make_layer(desk, 'ara'),
        **{f'eyes_{pose}': make_layer(mask_eyes, pose) for pose in ('open', 'left', 'right', 'blink', 'sleep')},
        **{f'key_{cell}': make_layer(key, cell, True) for cell in range(57)},
        'mouse_idle': make_layer(mouse), 'mouse_active': make_layer(mouse, True),
        'mouse_left': make_layer(mouse, True, 1), 'mouse_right': make_layer(mouse, True, 2),
        'mouse_both': make_layer(mouse, True, 3), 'zzz': make_layer(dream),
    }


def icon(_images, output):
    canvas = Canvas()
    mantle_back(canvas)
    mantle(canvas)
    shell(canvas)
    mask_eyes(canvas)
    encoded = io.BytesIO()
    canvas.surface.write_to_png(encoded)
    encoded.seek(0)
    with Image.open(encoded) as source:
        portrait = source.convert('RGBA')
    portrait = portrait.crop(portrait.getbbox())
    portrait.thumbnail((237, 237), Image.Resampling.LANCZOS)
    result = Image.new('RGBA', (256, 256))
    result.alpha_composite(portrait, ((256 - portrait.width) // 2, (256 - portrait.height) // 2))
    result.save(output)
