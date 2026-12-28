#!/usr/bin/env python3
"""Paints the loading screen over the original's, art/loading/screen.png.

Then run: tools/masks.py palette loading art/loading/screen.png && tools/masks.py make loading
"""
import os
import sys

from PIL import Image

from world import TOP
from colours import BRIGHT, DIM, TRANSPARENT, mix, rgb, step

sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
from orig import DISK  # noqa: E402

W, H = 256, 192


def original():
    d = open(DISK, 'rb').read()
    return d[5376:5376 + 5120] + d[10752:10752 + 1792]


def main():
    s = original()
    bit = [[s[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1 for x in range(W)] for y in range(H)]

    def pair(x, y):
        a = s[6144 + y // 8 * 32 + x // 8]
        c = BRIGHT if a & 64 else DIM
        return c[a & 7], c[a >> 3 & 7]

    flat = [[None] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            ink, paper = pair(x, y)
            near = [(x + i, y + j) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)) if 0 <= x + i < W and 0 <= y + j < H]
            diag = [(x + i, y + j) for i, j in ((1, 1), (-1, 1), (1, -1), (-1, -1)) if 0 <= x + i < W and 0 <= y + j < H]
            other = sum(bit[q][p] != bit[y][x] for p, q in near)
            same = sum(bit[q][p] == bit[y][x] for p, q in diag)
            if other >= len(near) - 1 and same >= len(diag) - 1:
                flat[y][x] = mix(ink, paper)
            else:
                flat[y][x] = ink if bit[y][x] else paper

    def lit(x, y):
        """Light from the top left. A flat area is rounder the nearer its edge is."""
        me = flat[y][x]
        if sum(me) == 0:
            return me

        def run(dx, dy):
            n = 0
            while n < 9 and 0 <= x + dx * (n + 1) < W and 0 <= y + dy * (n + 1) < H and flat[y + dy * (n + 1)][x + dx * (n + 1)] == me:
                n += 1
            return n
        up, down, left, right = run(0, -1), run(0, 1), run(-1, 0), run(1, 0)
        if min(up, left) == 0 and (down > 1 or right > 1):
            return step(me, 1)
        if min(down, right) == 0 and (up > 1 or left > 1):
            return step(me, -1)
        if y > 32 and min(down, right) <= 2 and min(up, left) > 3:
            return mix(me, step(me, -1), 0.5)
        return me

    colour, index = {TRANSPARENT: (7, 0, 6)}, {}
    im = Image.new('P', (W, H))
    for y in range(H):
        for x in range(W):
            c = lit(x, y)
            if c not in index:
                n = len(index)
                index[c] = n if n < TRANSPARENT else n + 1
                colour[index[c]] = c
            im.putpixel((x, y), index[c])
    p = []
    for i in range(256):
        p += rgb(colour.get(i, (0, 0, 0)))
    im.putpalette(p)
    im.save(os.path.join(TOP, 'art', 'loading', 'screen.png'))
    print(len(index), 'colours')


if __name__ == '__main__':
    main()
