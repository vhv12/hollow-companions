"""Hornet at the shared desk, drawn in its 300 by 254 coordinate space."""
from PIL import Image
from draw import make
from draw_ghost import shaded, desk, key, mouse, dream, INK


def train(c, wind=0):
    # The sewing needle and its looping silk sit behind the cloak.
    c.path('M201 130 C239 111 264 122 248 137 C236 149 226 131 243 125 C254 120 267 121 273 112',
           stroke='#dedad6', width=1.35)
    c.path('M48 185 L199 126 Q211 121 213 125 Q215 129 202 134 Z', '#bfc9d8', INK, 1.9)
    c.path('M52 183 L199 128', stroke='#f6f4ea', width=.95)
    c.path('M201 129 L209 126', stroke='#303040', width=2.2)
    c.path(f'M120 134 Q97 145 74 {150-wind} Q56 {154-wind} 42 {146-wind} '
           f'Q48 {164-wind} 70 168 L57 174 Q84 179 109 158 L143 148 Z',
           '#9f2947', INK, 2.3)
    c.path(f'M103 146 Q69 {165-wind} 50 {153-wind} Q65 172 90 158 Z', '#cd4358')


def cloak(c):
    shaded(c,'M121 129 Q139 124 155 130 Q167 145 179 154 L199 176 '
           'Q188 182 177 179 L182 186 Q164 189 150 179 L144 189 '
           'Q125 188 114 179 Q101 187 82 181 Q95 165 101 151 Z',
           (101,131,166,188), ((0,'#ef6873'),(.48,'#cd4055'),(1,'#762540')),INK,2.4)
    c.path('M120 139 Q118 159 100 178 M139 140 Q133 160 141 180 M154 141 Q161 161 179 174',
           stroke='#9c2c46',width=2)
    c.path('M116 127 Q136 133 156 125 L164 134 Q146 148 118 139 L110 133 Z',
           '#b7304b',INK,1.7)
    c.path('M119 131 Q139 138 156 129',stroke='#f18489',width=1.6)


def sleeves(c):
    for flip in (False, True):
        c.ctx.save()
        if flip:
            c.ctx.translate(278,0)
            c.ctx.scale(-1,1)
        c.path('M109 138 Q98 141 88 156 Q99 157 112 144 Z','#cb4055',INK,1.45)
        c.ctx.restore()


def mask(c):
    shaded(c,'M140 139 C112 135 95 123 92 102 C88 77 81 43 76 10 '
           'Q76 5 79 10 C94 33 109 56 122 71 Q129 80 139 80 '
           'Q150 80 160 65 C175 44 189 20 197 5 Q200 2 199 8 '
           'C195 40 188 72 185 97 Q183 128 150 138 Q145 141 140 139 Z',
           (98,55,179,131), ((0,'#fffdf2'),(.55,'#f7f4e9'),(1,'#cbd0d6')),INK,2.6)
    c.path('M82 24 Q92 63 101 83 Q94 63 82 24 Z','#dedee0')
    c.path('M194 21 Q187 53 169 77 Q183 64 194 21 Z','#e0e0df')


def eyes(c,pose):
    shift={'left':-2,'right':2}.get(pose,0)
    for x,angle in ((119,-.42),(160,.42)):
        c.ctx.save()
        c.ctx.translate(x+shift,113)
        c.ctx.rotate(angle)
        c.ellipse(0,0,8.3,3 if pose in ('sleep','blink') else 13.5,'#191923')
        c.ctx.restore()


def sprites():
    return {'tail_awake':make(train),'tail_asleep':make(train,-2),
            'tail_breeze_1':make(train,2),'tail_breeze_2':make(train,4),
            'body':make(cloak),'sleeves':make(sleeves),'head':make(mask),
            'desk':make(desk),'desk_ar':make(desk,'ara'),'zzz':make(dream),
            **{f'eyes_{p}':make(eyes,p) for p in ('open','left','right','blink','sleep')},
            **{f'key_{i}':make(key,i,True) for i in range(57)},
            **{f'mouse_{p}':make(mouse,active,button) for p,active,button in
               [('idle',False,0),('active',True,0),('left',True,1),('right',True,2),('both',True,3)]}}


def icon(images,output):
    portrait=Image.new('RGBA',(300,254))
    for name in ('tail_awake','body','head','eyes_open'):
        portrait.alpha_composite(images[name])
    portrait=portrait.crop(portrait.getbbox())
    portrait.thumbnail((246,246),Image.Resampling.LANCZOS)
    result=Image.new('RGBA',(256,256))
    result.alpha_composite(portrait,((256-portrait.width)//2,(256-portrait.height)//2))
    result.save(output)
