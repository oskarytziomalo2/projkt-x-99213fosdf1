# Hi-res boss sprites for Deepwild (Ultra/High/Medium all use them). Generates boss_hd.h
from PIL import Image, ImageDraw
import math, random

def new(w, h): return Image.new('RGBA', (w, h), (0, 0, 0, 0))
def hexc(c, a=255): return ((c >> 16) & 255, (c >> 8) & 255, c & 255, a)
def mix(c, d, t):
    return tuple(int(c[i] + (d[i] - c[i]) * t) for i in range(3)) + (255,)

def shaded_ellipse(im, box, base, light=(0.35, 0.3), hi=0.45, lo=0.45):
    """ellipse with a soft top-left light and darker bottom-right"""
    x0, y0, x1, y1 = box; cx, cy = (x0 + x1) / 2, (y0 + y1) / 2; rx, ry = (x1 - x0) / 2, (y1 - y0) / 2
    b = hexc(base); p = im.load()
    for y in range(int(y0), int(y1) + 1):
        for x in range(int(x0), int(x1) + 1):
            dx, dy = (x + 0.5 - cx) / max(rx, 0.5), (y + 0.5 - cy) / max(ry, 0.5)
            d = dx * dx + dy * dy
            if d > 1 or not (0 <= x < im.width and 0 <= y < im.height): continue
            l = -(dx * 0.7 + dy * 0.8)            # light from top-left
            t = max(-1, min(1, l)) * 0.5 + 0.5
            c = mix(b, (255, 255, 255), (t - 0.6) * hi * 2) if t > 0.6 else mix(b, (0, 0, 0), (0.6 - t) * lo * 1.6)
            if d > 0.82: c = mix(c, (0, 0, 0), 0.25)
            p[x, y] = c

def shaded_rect(im, box, base, bevel=1):
    x0, y0, x1, y1 = box; d = ImageDraw.Draw(im); b = hexc(base)
    d.rectangle(box, fill=b)
    d.line([(x0, y0), (x1, y0)], fill=mix(b, (255, 255, 255), 0.35)); d.line([(x0, y0), (x0, y1)], fill=mix(b, (255, 255, 255), 0.2))
    d.line([(x0, y1), (x1, y1)], fill=mix(b, (0, 0, 0), 0.4)); d.line([(x1, y0), (x1, y1)], fill=mix(b, (0, 0, 0), 0.3))

def poly(im, pts, base): ImageDraw.Draw(im).polygon(pts, fill=hexc(base))
def line(im, pts, c, w=1): ImageDraw.Draw(im).line(pts, fill=hexc(c), width=w)
def px(im, x, y, c):
    if 0 <= x < im.width and 0 <= y < im.height: im.load()[x, y] = hexc(c)
def noise(im, amt, seed, onlyc=None):
    random.seed(seed); p = im.load()
    for y in range(im.height):
        for x in range(im.width):
            c = p[x, y]
            if c[3] and random.random() < amt:
                p[x, y] = mix(c, (0, 0, 0), 0.18) if random.random() < 0.6 else mix(c, (255, 255, 255), 0.12)

# ---------------- Zombie King 34x42 ----------------
def zombie_king(f):
    im = new(34, 42)
    leg = 1 if f else 0
    # legs (dark trousers) + boots
    shaded_rect(im, (11, 30 - leg, 15, 38 - leg), 0x3a2f4a); shaded_rect(im, (19, 30 + leg - 1, 23, 38 + leg - 1), 0x3a2f4a)
    shaded_rect(im, (10, 38 - leg, 15, 40 - leg), 0x2a1e16); shaded_rect(im, (19, 38 + leg - 1, 24, 40 + leg - 1), 0x2a1e16)
    # royal cape behind
    poly(im, [(7, 14), (27, 14), (31, 37), (24, 34), (17, 38), (10, 34), (3, 37)], 0x5a1a6a)
    poly(im, [(8, 15), (12, 15), (8, 33), (4, 36)], 0x7a2a8e)
    line(im, [(17, 16), (17, 36)], 0x45104f)
    # body / tattered tunic
    shaded_ellipse(im, (9, 15, 25, 32), 0x6a8a4a)
    shaded_rect(im, (11, 18, 23, 30), 0x7a2a2a)
    line(im, [(11, 24), (23, 24)], 0xd8a030); line(im, [(11, 25), (23, 25)], 0x8a5a18)   # golden belt
    px(im, 17, 24, 0xff4060); px(im, 17, 25, 0xa02040)
    for x in (12, 15, 20, 22): px(im, x, 30, 0x4a1a1a)                                   # torn hem
    # arms
    ay = -4 if f else 0
    shaded_ellipse(im, (4, 17 + ay, 11, 31 + ay), 0x6a8a4a); shaded_ellipse(im, (23, 17 - ay // 2, 30, 31 - ay // 2), 0x6a8a4a)
    shaded_ellipse(im, (3, 28 + ay, 9, 33 + ay), 0x5a7a3a); shaded_ellipse(im, (25, 28 - ay // 2, 31, 33 - ay // 2), 0x5a7a3a)
    for k in range(3): px(im, 4 + k * 2, 33 + ay, 0xd8d0b0); px(im, 26 + k * 2, 33 - ay // 2, 0xd8d0b0)  # claws
    # head
    shaded_ellipse(im, (10, 4, 24, 17), 0x7a9a58)
    line(im, [(12, 14), (22, 14)], 0x3a2a20); [px(im, x, 14, 0xe8e0c0) for x in (13, 15, 19, 21)]   # teeth
    for ex in (13, 20):
        px(im, ex, 10, 0xff2020); px(im, ex + 1, 10, 0xff8080); px(im, ex, 11, 0xa01010); px(im, ex + 1, 11, 0xff2020)
    line(im, [(12, 9), (15, 10)], 0x2a3a1a); line(im, [(19, 10), (22, 9)], 0x2a3a1a)            # angry brows
    px(im, 16, 7, 0x4a6a30); px(im, 21, 13, 0x4a6a30)
    # crown
    poly(im, [(10, 6), (24, 6), (24, 1), (21, 4), (19, 0), (17, 4), (15, 0), (13, 4), (10, 1)], 0xe8b020)
    line(im, [(10, 6), (24, 6)], 0x9a6a10); line(im, [(11, 5), (23, 5)], 0xffe070)
    for gx, gc in ((12, 0x40c0ff), (17, 0xff3050), (22, 0x40e080)): px(im, gx, 4, gc)
    noise(im, 0.06, 11 + f)
    return im

# ---------------- Ice Golem 38x42 ----------------
def ice_golem(f):
    im = new(38, 42); lift = 1 if f else 0
    ICE, ICED, ICEL = 0x8ac8f0, 0x4a88c0, 0xd8f0ff
    shaded_rect(im, (10, 31, 16, 40), ICED); shaded_rect(im, (22, 31 - lift, 28, 40 - lift), ICED)        # legs
    shaded_rect(im, (8, 13, 30, 33), ICE)                                                                  # torso block
    poly(im, [(8, 13), (30, 13), (27, 9), (11, 9)], ICEL)
    for (x0, y0, x1, y1) in ((10, 16, 17, 22), (20, 24, 28, 31), (11, 26, 16, 31)): line(im, [(x0, y0), (x1, y1)], ICED)   # cracks
    shaded_ellipse(im, (15, 18, 23, 26), 0x40e8ff, hi=0.9)                                                   # glowing core
    px(im, 18, 20, 0xffffff); px(im, 19, 21, 0xffffff)
    ay = -3 if f else 0
    shaded_rect(im, (1, 14 + ay, 7, 30 + ay), ICE); shaded_rect(im, (31, 14 - ay, 37, 30 - ay), ICE)          # arms
    shaded_rect(im, (0, 29 + ay, 8, 35 + ay), ICED); shaded_rect(im, (30, 29 - ay, 38 - 1, 35 - ay), ICED)    # fists
    for sx, sy in ((3, 13 + ay), (33, 13 - ay)):                                                             # shoulder crystals
        poly(im, [(sx - 2, sy + 1), (sx, sy - 6), (sx + 2, sy + 1)], ICEL); poly(im, [(sx + 1, sy + 1), (sx + 3, sy - 3), (sx + 4, sy + 1)], ICE)
    shaded_rect(im, (13, 2, 25, 12), ICE)                                                                  # head
    poly(im, [(13, 2), (25, 2), (23, 0), (15, 0)], ICEL)
    line(im, [(15, 7), (17, 7)], 0x60ffff); line(im, [(21, 7), (23, 7)], 0x60ffff); px(im, 16, 6, 0xffffff); px(im, 22, 6, 0xffffff)
    line(im, [(16, 10), (22, 10)], ICED)
    for k in range(5): px(im, 9 + k * 5, 33, ICEL)                                                         # frost drips
    noise(im, 0.05, 21 + f)
    return im

# ---------------- Spider Queen 46x34 ----------------
def spider_queen(f):
    im = new(46, 34)
    LEG, LEGD = 0x3a2a4a, 0x22182e
    for side in (-1, 1):
        for k in range(4):
            bx, by = 23 + side * 6, 15 + k * 3
            ph = (k + f) % 2
            kx, ky = 23 + side * (14 + k * 1.5), 7 + k * 4 - (3 if ph else 0)
            ex, ey = 23 + side * (21 - k * 0.5), 24 + k * 2 + (0 if ph else -2)
            line(im, [(bx, by), (kx, ky)], LEG, 2); line(im, [(kx, ky), (ex, ey)], LEGD, 2)
            px(im, int(kx), int(ky), 0x6a4a7a)
    shaded_ellipse(im, (12, 13, 36, 33), 0x4a1a5a, hi=0.6)                                # abdomen
    for (x, y) in ((24, 18), (20, 22), (28, 22), (24, 26)): shaded_ellipse(im, (x - 2, y - 2, x + 2, y + 2), 0xd040a0, hi=0.9)  # pattern
    line(im, [(24, 15), (24, 31)], 0x2a0e34)
    shaded_ellipse(im, (15, 6, 33, 18), 0x5a2a6a)                                         # head/thorax
    for (x, y, r) in ((20, 10, 1), (28, 10, 1), (22, 12, 0), (26, 12, 0), (24, 9, 0), (19, 13, 0), (29, 13, 0)):
        px(im, x, y, 0xff2030); px(im, x + 1, y, 0xff8090) if r else None
    line(im, [(21, 16), (19, 19)], 0xd8d0c0); line(im, [(27, 16), (29, 19)], 0xd8d0c0)            # fangs
    poly(im, [(18, 7), (30, 7), (30, 3), (27, 5), (24, 1), (21, 5), (18, 3)], 0xe8b020)                   # crown
    line(im, [(18, 7), (30, 7)], 0x9a6a10); px(im, 24, 4, 0x40e080)
    noise(im, 0.05, 31 + f)
    return im

# ---------------- Dragon 66x50 ----------------
def dragon(f):
    im = new(66, 50)
    R, RD, RL, BEL, WING, WINGD = 0xc82a1c, 0x7a140c, 0xff6a3a, 0xf0c050, 0x9a1e18, 0x5a0e0a
    up = f == 1
    for side in (-1, 1):                                                                  # wings
        sx = 33 + side * 6
        tip = (33 + side * 32, 2 if up else 16)
        mid = (33 + side * 22, 0 if up else 10)
        low = (33 + side * 28, 26 if up else 30)
        poly(im, [(sx, 18), mid, tip, low, (33 + side * 16, 28), (sx, 26)], WING)
        for t in (0.35, 0.65, 0.95):
            line(im, [(sx, 19), (int(sx + (low[0] - sx) * t + (tip[0] - low[0]) * t * 0.6), int(26 + (low[1] - 26) * t - (low[1] - tip[1]) * t * 0.5))], WINGD)
        line(im, [(sx, 18), mid, tip], RD, 2)
        px(im, tip[0], tip[1], 0xe8e0d0)
    line(im, [(33, 34), (40, 42), (50, 44), (58, 40), (62, 44)], RD, 3); line(im, [(33, 34), (40, 41), (50, 43), (58, 39)], R, 1)   # tail
    poly(im, [(60, 40), (65, 44), (60, 47)], 0xe8e0d0)
    shaded_ellipse(im, (23, 18, 43, 40), R, hi=0.6)                                       # body
    shaded_ellipse(im, (28, 24, 38, 39), BEL, hi=0.5)                                     # belly
    for y in range(26, 39, 3): line(im, [(29, y), (37, y)], 0xc89030)
    shaded_ellipse(im, (21, 34, 28, 42), RD); shaded_ellipse(im, (38, 34, 45, 42), RD)    # feet
    for x in (21, 24, 27, 38, 41, 44): px(im, x, 42, 0xe8e0d0)
    shaded_ellipse(im, (28, 10, 38, 22), R)                                               # neck
    shaded_ellipse(im, (25, 2, 41, 15), R, hi=0.7)                                        # head
    shaded_ellipse(im, (29, 9, 37, 16), RL)                                               # snout
    px(im, 31, 13, 0x2a0a06); px(im, 35, 13, 0x2a0a06)                                    # nostrils
    for ex in (28, 37): px(im, ex, 7, 0xffe040); px(im, ex + 1, 7, 0xffffff); px(im, ex, 8, 0xff8020)
    poly(im, [(26, 4), (22, 0), (28, 3)], 0xe8e0d0); poly(im, [(40, 4), (44, 0), (38, 3)], 0xe8e0d0)    # horns
    for x in range(30, 37, 2): px(im, x, 2, 0xff8a50)                                     # spikes
    for y in range(18, 34, 3): px(im, 33, y, 0xff8a50)
    if f: [px(im, 33 + random.randint(-2, 2), 16 + k, 0xffb030) for k in range(2)]         # ember breath
    noise(im, 0.05, 41 + f)
    return im

# ---------------- Dungeon Warden 34x42 ----------------
def warden(f):
    im = new(34, 42)
    ST, STD, STL, GLOW = 0x6a6a7a, 0x3a3a4a, 0x9a9aaa, 0x60e0ff
    leg = 1 if f else 0
    shaded_rect(im, (10, 30 - leg, 15, 40 - leg), STD); shaded_rect(im, (19, 30 + leg - 1, 24, 40 + leg - 1), STD)
    shaded_rect(im, (8, 14, 26, 31), ST)                                                  # armored torso
    line(im, [(17, 15), (17, 30)], STD); poly(im, [(12, 18), (22, 18), (17, 26)], 0x4a4a5a)
    px(im, 17, 21, GLOW); px(im, 17, 22, 0xffffff)
    shaded_ellipse(im, (4, 13, 12, 20), STL); shaded_ellipse(im, (22, 13, 30, 20), STL)   # pauldrons
    shaded_rect(im, (24, 19, 28, 29), ST)                                                 # right arm
    sw = -3 if f else 0                                                                   # halberd
    line(im, [(30, 6 + sw), (30, 40)], 0x6a4a2a, 2)
    poly(im, [(30, 4 + sw), (34 - 1, 8 + sw), (30, 13 + sw), (27, 8 + sw)], 0xc8c8d8); px(im, 30, 3 + sw, 0xffffff)
    shaded_rect(im, (1, 17, 10, 32), 0x5a3a2a)                                            # tower shield
    shaded_rect(im, (2, 18, 9, 31), 0x7a5a3a); line(im, [(5, 18), (5, 31)], 0xc8a040); line(im, [(2, 24), (9, 24)], 0xc8a040)
    shaded_rect(im, (11, 2, 23, 14), ST)                                                  # helmet
    poly(im, [(11, 2), (23, 2), (21, 0), (13, 0)], STL)
    line(im, [(13, 7), (21, 7)], 0x101018); line(im, [(14, 7), (16, 7)], GLOW); line(im, [(18, 7), (20, 7)], GLOW)
    line(im, [(17, 8), (17, 12)], STD)
    poly(im, [(16, 0), (18, 0), (19, -4 + 4), (17, -3 + 3)], 0xc02020)
    noise(im, 0.07, 51 + f)
    return im

BOSSES = [('ZKING', zombie_king), ('ICEGOLEM', ice_golem), ('SPIDERQ', spider_queen), ('DRAGON', dragon), ('WARDEN', warden)]
out = ['/* generated by boss_art.py - hi-res boss sprites (0 = transparent, else 0xFFRRGGBB) */']
prev = []
for name, fn in BOSSES:
    for f in (0, 1):
        im = fn(f); w, h = im.size; p = im.load()
        vals = []
        for y in range(h):
            for x in range(w):
                c = p[x, y]; vals.append('0' if c[3] < 128 else '0x%02X%02X%02X%02X' % (255, c[0], c[1], c[2]))
        out.append('static const uint32_t BHD_%s_%d[%d] = {%s};' % (name, f, w * h, ','.join(vals)))
        prev.append(im.resize((w * 4, h * 4), Image.NEAREST))
out.append('static const uint32_t *BHD_DATA[10] = {%s};' % ','.join('BHD_%s_%d' % (n, f) for n, _ in BOSSES for f in (0, 1)))
out.append('static const int BHD_W[10] = {%s};' % ','.join(str(fn(0).size[0]) for _, fn in BOSSES for f in (0, 1)))
out.append('static const int BHD_H[10] = {%s};' % ','.join(str(fn(0).size[1]) for _, fn in BOSSES for f in (0, 1)))
open('boss_hd.h', 'w').write('\n'.join(out) + '\n')
W = sum(i.width for i in prev) + 10 * len(prev); H = max(i.height for i in prev)
sheet = Image.new('RGBA', (W, H), (40, 60, 40, 255)); x = 0
for i in prev: sheet.paste(i, (x, 0), i); x += i.width + 10
sheet.save('/tmp/bosses.png'); print('ok')
