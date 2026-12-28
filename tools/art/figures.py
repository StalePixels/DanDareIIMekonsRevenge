#!/usr/bin/env python3
"""Paints the figures over the original's, art/figures/*.png.

Then run: tools/masks.py palette figures art/figures/00_treen_left0.png && tools/masks.py make figures
"""
import os

from PIL import Image

from world import MEM, TOP
from colours import TRANSPARENT, mix, rgb
from tables import KINDS, POSES, figure

W, H = 32, 24

# From dark to light.
RAMPS = {
    'green skin': [(0, 2, 0), (1, 4, 0), (2, 6, 1), (5, 7, 3)],
    'skin': [(2, 1, 1), (5, 3, 2), (7, 5, 3), (7, 6, 5)],
    'eye': [(4, 1, 0), (7, 4, 0), (7, 6, 1), (7, 7, 5)],
    'helmet': [(1, 1, 2), (3, 4, 5), (5, 6, 7), (7, 7, 7)],
    'fleet': [(0, 1, 1), (1, 3, 2), (2, 5, 3), (5, 7, 5)],
    'gold': [(2, 1, 0), (4, 3, 0), (6, 5, 1), (7, 7, 3)],
    'orange': [(2, 0, 0), (5, 2, 0), (7, 4, 0), (7, 6, 2)],
    'robe': [(1, 0, 2), (3, 1, 4), (5, 2, 6), (7, 4, 7)],
    'steel': [(1, 1, 2), (3, 3, 4), (5, 5, 6), (7, 7, 7)],
    'blue': [(0, 0, 2), (0, 2, 5), (1, 4, 7), (5, 7, 7)],
    'red': [(2, 0, 0), (4, 0, 0), (7, 1, 0), (7, 5, 3)],
    'gun': [(1, 1, 1), (3, 3, 3), (5, 5, 5), (7, 7, 6)],
    'boot': [(1, 0, 0), (3, 1, 0), (5, 3, 1), (6, 5, 3)],
}
OUTLINE = (0, 0, 1)
KIND = {
    'treen': dict(head='green skin', face='green skin', suit='gold', nose='blue', plate='steel'),
    'rider': dict(head='helmet', face='skin', suit='fleet', nose='red', plate='steel'),
    'trooper': dict(head='helmet', face='skin', suit='orange', nose='steel', plate='boot'),
}
FIRE = [(7, 7, 6), (7, 7, 2), (7, 5, 0), (7, 3, 0), (5, 1, 0), (3, 0, 0)]


def bits(n):
    a = 0xB300 + 96 * n
    return [[MEM[a + 4 * y + x // 8] >> (7 - x % 8) & 1 for x in range(W)] for y in range(H)]


def at(g, x, y):
    return g[y][x] if 0 <= x < W and 0 <= y < H else 0


def blob(g):
    """The nose of a bike: what is left of 3 by 3 squares, joined, above the plate."""
    core = {(x, y) for y in range(11, 20) for x in range(W)
            if all(at(g, x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1))}
    best = set()
    while core:
        todo, part = [core.pop()], set()
        while todo:
            p = todo.pop()
            part.add(p)
            for i in (-1, 0, 1):
                for j in (-1, 0, 1):
                    q = p[0] + i, p[1] + j
                    if q in core:
                        core.remove(q)
                        todo.append(q)
        if len(part) > len(best):
            best = part
    return {(x + i, y + j) for x, y in best for i in (-1, 0, 1) for j in (-1, 0, 1)} if len(best) > 4 else set()


def regions(name, pose, g):
    """What each lit pixel is."""
    out = {}
    p = POSES[pose]
    left = p.startswith('left') or p == 'fire_left' or p == 'turn0'
    right = p.startswith('right') or p == 'fire_right' or p == 'turn2'
    k = KIND.get(name)
    lit = [(x, y) for y in range(H) for x in range(W) if g[y][x]]
    head = [x for x, y in lit if y <= 4] or [16]
    middle = (min(head) + max(head)) / 2
    nose = blob(g) if name in ('treen', 'rider') else set()
    for x, y in lit:
        ahead = middle - x if left else x - middle if right else 0      # towards where he looks
        if name == 'mekon':
            r = 'green skin' if y <= 10 else 'robe' if y <= 18 else 'gold' if y <= 20 else 'steel'
            if 4 <= y <= 7 and (abs(x - middle) in range(2, 7) if not (left or right) else 3 <= ahead <= 8):
                r = 'eye'
            if 11 <= y <= 14 and ahead > 5:
                r = 'green skin'            # his hand
        elif (x, y) in nose:
            r = k['nose']
        elif y <= (3 if name != 'treen' else 6) or (y <= 6 and abs(x - middle) > 4 and not (left or right)):
            r = k['head']
        elif y <= 7 and abs(x - middle) <= 5 and ahead < 7:
            r = k['face']
        elif ahead > 6 and 5 <= y <= 9:
            r = 'gun'
        elif name == 'trooper':
            back = ahead < -4 and (left or right)
            r = 'steel' if back and (y <= 9 or y >= 15) else 'boot' if y >= 19 else k['suit']
        elif y >= 20:
            r = k['plate']
        elif y >= 16:
            r = 'boot' if ahead > 1 else k['plate']
        else:
            r = k['suit']
        out[x, y] = r
    return out, nose


def ball(x, y, xs, ys):
    """Light on a ball, 0 to 3, from its box."""
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    rx, ry = max(2, (max(xs) - min(xs)) / 2), max(2, (max(ys) - min(ys)) / 2)
    d = -(x - cx) / rx * 0.5 - (y - cy) / ry * 0.8
    return 3 if d > 0.55 else 2 if d > -0.2 else 1


def ring(n, g):
    """A blast: hot inside, dark at the edge."""
    lit = [(x, y) for y in range(H) for x in range(W) if g[y][x]]
    cx = sum(x for x, _ in lit) / len(lit)
    cy = sum(y for _, y in lit) / len(lit)
    far = max(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 for x, y in lit)
    return {(x, y): FIRE[min(5, int(((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 / far * 5.4))] for x, y in lit}


def paint(n):
    """{(x, y): colour} of figure n."""
    name, first = max((k for k in KINDS if k[1] <= n), key=lambda k: k[1])
    g, pose = bits(n), n - first
    if POSES[pose].startswith('ring'):
        return ring(n, g)
    what, nose = regions(name, pose, g)
    out = {}
    skull = [(x, y) for (x, y), r in what.items() if name == 'mekon' and r in ('green skin', 'eye') and y <= 10]
    for (x, y), r in what.items():
        if (x, y) in nose:
            s = ball(x, y, [p[0] for p in nose], [p[1] for p in nose])
        elif (x, y) in skull and r == 'green skin':
            s = ball(x, y, [p[0] for p in skull], [p[1] for p in skull])
        else:
            up, down = at(g, x, y - 1), at(g, x, y + 1)
            s = 3 if not up and down else 1 if up and not down else 2
        out[x, y] = RAMPS[r][s]
    # a dark line that he has on both sides of it is his own shadow, not what is behind
    for y in range(H):
        for x in range(W):
            if g[y][x]:
                continue
            for dx, dy in ((1, 0), (0, 1), (1, 1), (1, -1)):
                a = next(((x - dx * i, y - dy * i) for i in (1, 2) if at(g, x - dx * i, y - dy * i)), None)
                b = next(((x + dx * i, y + dy * i) for i in (1, 2) if at(g, x + dx * i, y + dy * i)), None)
                if a and b:
                    out[x, y] = mix(RAMPS[what[a]][0], OUTLINE, 0.3)
                    break
    line = {(x + i, y + j) for x, y in out for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))} - set(out)
    for x, y in line:
        if 0 <= x < W and 0 <= y < H:
            out[x, y] = OUTLINE
    return out


def main():
    index, colour = {}, {TRANSPARENT: (7, 0, 6)}
    pictures = []
    for n in range(62):
        p = paint(n)
        im = Image.new('P', (W, H), TRANSPARENT)
        for (x, y), c in p.items():
            if c not in index:
                index[c] = len(index) + 1
                colour[index[c]] = c
            im.putpixel((x, y), index[c])
        pictures.append((n, im))
    flat = []
    for i in range(256):
        flat += rgb(colour.get(i, (0, 0, 0)))
    for n, im in pictures:
        im.putpalette(flat)
        im.save(os.path.join(TOP, 'art', figure(n) + '.png'))
    print(len(index), 'colours')
    return pictures


if __name__ == '__main__':
    main()
