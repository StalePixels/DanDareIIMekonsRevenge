#!/usr/bin/env python3
"""Paints the tiles over the original's, art/tiles/*.png, and our own walls, data/back.bin.

Then run: tools/masks.py palette tiles art/tiles/a0.png && tools/masks.py make tiles
"""
import os
import random
from collections import Counter, defaultdict

from PIL import Image

from world import TOP, cells, glyph, lay, used
from colours import BLACK, BRIGHT, DIM, Palette, mix, rgb, step

pal = Palette()


# --- the original's tiles, with what is usually beside them -------------------

def around():
    """{tile: [left, right, up, down]}: its most common neighbours."""
    seen = defaultdict(lambda: [Counter() for _ in range(4)])
    for r in used():
        c = cells(r)
        for i, t in enumerate(c):
            for k, (d, ok) in enumerate(((-1, i % 32 > 0), (1, i % 32 < 31), (-32, i >= 32), (32, i < 576))):
                if ok:
                    seen[t][k][c[i + d]] += 1
    menu = [lay(0x40, False)[0], lay(0x00, False)[0], lay(0x20, False)[0]]
    for m in menu:
        for i, t in enumerate(m):
            for k, (d, ok) in enumerate(((-1, i % 32 > 0), (1, i % 32 < 31), (-32, i >= 32), (32, i < 736))):
                if ok:
                    seen[512 + t][k][512 + m[i + d]] += 1
    return {t: [c.most_common(1)[0][0] if c else None for c in n] for t, n in seen.items()}


def solid():
    """How often a tile is solid, 0 to 1."""
    n, s = Counter(), Counter()
    for r in used():
        tile, flag = lay(r)
        for t, f in zip(tile[:608], flag):
            k = t | (256 if f & 0x40 else 0)
            n[k] += 1
            s[k] += f >> 7
    return {k: s[k] / n[k] for k in n}


AROUND, SOLID = around(), solid()

# Dan's face in the menu: what is yellow there is skin.
FACE = {512 + lay(0x00, False)[0][32 * y + x] for y in range(1, 7) for x in range(22, 30)} - {512, 512 + 32}
SKIN = {BRIGHT[6]: (7, 5, 4), DIM[6]: (5, 3, 2)}


def field(t):
    """24 by 24 pixels: the tile in the middle, its neighbours around. (ink bit, ink, paper)."""
    out = [[None] * 24 for _ in range(24)]
    n = AROUND.get(t, [None] * 4)
    for who, ox, oy in ((t, 8, 8), (n[0], 0, 8), (n[1], 16, 8), (n[2], 8, 0), (n[3], 8, 16)):
        if who is None:
            continue
        g, a = glyph(who)
        c = BRIGHT if a & 64 else DIM
        ink, paper = c[a & 7], c[a >> 3 & 7]
        if who in FACE:
            ink, paper = SKIN.get(ink, ink), SKIN.get(paper, paper)
        for y in range(8):
            for x in range(8):
                out[oy + y][ox + x] = g[y] >> (7 - x) & 1, ink, paper
    return out


def tones(f):
    """The colour of each pixel, with a chess board as one tone between its two."""
    def pixel(x, y):
        p = f[y][x]
        if p is None:
            return None
        b, ink, paper = p
        same = other = 0
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            q = f[y + dy][x + dx] if 0 <= x + dx < 24 and 0 <= y + dy < 24 else None
            if q is None:
                continue
            if q[0] == b:
                same += 1
            else:
                other += 1
        if other >= 3 and same <= 1 and diagonal(x, y, b):
            return mix(ink, paper)
        return ink if b else paper

    def diagonal(x, y, b):
        n = 0
        for dx, dy in ((-1, -1), (1, 1), (-1, 1), (1, -1)):
            q = f[y + dy][x + dx] if 0 <= x + dx < 24 and 0 <= y + dy < 24 else None
            n += q is not None and q[0] == b
        return n >= 3
    return [[pixel(x, y) for x in range(24)] for y in range(24)]


def fade(c, n):
    """A little darker: one level of each part, blue last."""
    for _ in range(n):
        c = max(0, c[0] - 1), max(0, c[1] - 1), max(0, c[2] - (c[2] < 7 and c[2] > 1))
    return c


def light(c, x, y):
    """Edges: light from the top left, dark at the bottom right. Flat areas fall off downwards."""
    me = c[y][x]
    if me == (0, 0, 0):
        return me
    up, left, down, right = (c[y + dy][x + dx] or me for dx, dy in ((0, -1), (-1, 0), (0, 1), (1, 0)))
    s = sum(me)
    n = 0
    top = bottom = 0                # where it is in its own run from top to bottom
    while top < 8 and y - top - 1 >= 0 and c[y - top - 1][x] == me:
        top += 1
    while bottom < 8 and y + bottom + 1 < 24 and c[y + bottom + 1][x] == me:
        bottom += 1
    flat = c[y][x - 1] in (me, None) and c[y][x + 1] in (me, None)
    if flat and 3 <= top + bottom + 1 <= 8 and top > bottom:
        me = fade(me, 1 if bottom else 2)
    if sum(up) < s - 5:
        n += 1
    elif sum(left) < s - 5:
        n += 1
    if sum(down) < s - 5:
        n -= 1
    elif sum(right) < s - 5 and n == 0:
        n -= 1
    if n > 0 and s >= 19:
        n = 0
    return step(me, max(-1, min(1, n)))


def smooth(c):
    """Bands of colour that run up and down, as on a pipe, get a tone between them."""
    out = [r[:] for r in c]
    for y in range(8, 16):
        for x in range(8, 16):
            me = c[y][x]
            if me is None or me == (0, 0, 0):
                continue
            for dx in (-1, 1):
                q = c[y][x + dx]
                if q and q != (0, 0, 0) and q != me and c[y][x - dx] == me \
                        and all((c[y + k][x] in (me, None)) and (c[y + k][x + dx] in (q, None)) for k in (-1, 1)):
                    out[y][x] = mix(me, q, 0.4)
    return out


def paint(t):
    """8 rows of 8 indexes."""
    code, front = t & 255, (t & 255) >= 7 or t >= 512
    f = field(t)
    c = smooth(tones(f))
    picture = [[light(c, x, y) for x in range(8, 16)] for y in range(8, 16)]
    black = sum(p == (0, 0, 0) for r in picture for p in r)
    air = not front or (t < 512 and SOLID.get(t, 1) < 0.5 and black >= 32)
    if t >= 512 and black == 64:
        air = True
    out = []
    for r in picture:
        out.append([(0 if air else BLACK) if p == (0, 0, 0) else pal.index(p, front) for p in r])
    return out


# --- our own walls -------------------------------------------------------------

def wall(kind):
    """64 by 64 pixels that join with themselves: plates with seams, rivets and slots."""
    dark, low, base, high, lamp = {
        'blue': ((0, 0, 1), (0, 1, 2), (1, 1, 3), (1, 2, 4), (2, 5, 7)),
        'red': ((1, 0, 0), (2, 0, 0), (3, 0, 1), (4, 1, 1), (7, 4, 1)),
    }[kind]
    p = [[base] * 64 for _ in range(64)]
    rnd = random.Random({'blue': 3, 'red': 5}[kind])
    plates = [(0, 0, 32, 24), (32, 0, 32, 40), (0, 24, 32, 40), (32, 40, 16, 24), (48, 40, 16, 24)]
    for n, (x0, y0, w, h) in enumerate(plates):
        for y in range(h):
            for x in range(w):
                c = base if y < h * 2 // 3 else low
                if x == 0 or y == 0:
                    c = dark
                elif x == 1 or y == 1:
                    c = high
                elif x == w - 1 or y == h - 1:
                    c = low
                p[y0 + y][x0 + x] = c
        for x, y in ((4, 4), (w - 4, 4), (4, h - 4), (w - 4, h - 4)):
            p[y0 + y][x0 + x] = high
            p[y0 + y + 1][x0 + x] = dark
        if n == 1:                  # slots to breathe
            for k in range(4):
                for x in range(w // 4, w * 3 // 4):
                    p[y0 + h // 2 - 6 + 3 * k][x0 + x] = dark
                    p[y0 + h // 2 - 5 + 3 * k][x0 + x] = high
        if n == 3:                  # two lamps
            for k in range(2):
                p[y0 + h // 2][x0 + 5 + 4 * k] = lamp
                p[y0 + h // 2][x0 + 6 + 4 * k] = mix(lamp, base)
                p[y0 + h // 2 + 1][x0 + 5 + 4 * k] = dark
        if n == 2:                  # a long groove
            y = y0 + 6 + rnd.randrange(4)
            for x in range(6, w - 6):
                p[y][x0 + x] = dark
                p[y + 1][x0 + x] = high
    return p


def sheet(name, tiles):
    im = Image.new('P', (8, 8 * len(tiles)))
    for n, t in enumerate(tiles):
        for y, r in enumerate(t):
            for x, i in enumerate(r):
                im.putpixel((x, 8 * n + y), i)
    im.putpalette(pal.flat())
    im.save(os.path.join(TOP, 'art', 'tiles', name + '.png'))


def main():
    walls = [[[pal.index(c, False) for c in r] for r in wall(k)] for k in ('blue', 'red')]
    order = list(range(0, 768))
    painted = {t: paint(t) for t in order}
    for s, name in enumerate('abc'):
        for h in range(2):
            sheet('%s%d' % (name, h), [painted[256 * s + 128 * h + i] for i in range(128)])
    data = bytearray()
    for w in walls:                 # cut in tiles, row by row
        for row in range(8):
            for col in range(8):
                for y in range(8):
                    data += bytes(w[row * 8 + y][col * 8:col * 8 + 8])
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    open(os.path.join(TOP, 'data', 'back.bin'), 'wb').write(data)
    print('colours behind', pal.next[False] - 1, 'in front', pal.next[True] - 81)
    return painted, walls


if __name__ == '__main__':
    main()
