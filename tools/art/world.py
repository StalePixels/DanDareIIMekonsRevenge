"""The rooms of the original, laid as the game lays them, for the programs that paint.

rooms() gives {room: (tile, front)}: 19 rows of 32 cells, a tile number with 256 more for
set B, and which cells are in front of everybody.
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
from orig import MEM, TOP  # noqa: E402

W = lambda a: MEM[a] | MEM[a + 1] << 8
BLOCKS = 0x6500


def record(at, n):
    for _ in range(n):
        at += 2 + W(at)
    return at + 2, W(at)


_at, _n = record(BLOCKS, 255)
ROOMS = _at + _n + 1


def block(n, pos, tile, flag):
    at, left = record(BLOCKS, n)
    cell, bits = pos & 0x3FF, pos >> 8 & 0xC0
    while left > 0 and cell < 768:
        t, run = MEM[at], 1
        at, left = at + 1, left - 1
        if not t:
            cell += MEM[at]
            at, left = at + 1, left - 1
            continue
        if t == 5:
            t, run = MEM[at], MEM[at + 1]
            at, left = at + 2, left - 2
        for _ in range(run):
            if cell < 768:
                tile[cell], flag[cell] = t, (flag[cell] & 0xBF) | bits
            cell += 1


def lay(room, stars=True, tile=None, flag=None):
    tile = [0] * 768 if tile is None else tile
    flag = [0] * 768 if flag is None else flag
    at, n = record(ROOMS, room)
    for i in range(at, at + n, 3):
        if MEM[i] == 0xFF:
            lay(MEM[i + 1], stars, tile, flag)
        else:
            block(MEM[i], W(i + 1), tile, flag)
    if stars:
        block(0, 0, tile, flag)
    return tile, flag


def used():
    return [n for n in range(2, 255) if n not in (0x20, 0x40) and record(ROOMS, n)[1]]


def cells(room):
    tile, flag = lay(room)
    return [t | (256 if f & 0x40 else 0) for t, f in zip(tile, flag)][:608]


def glyph(t):
    """The 8 bytes of a tile, 0 to 767, and its attribute."""
    base = 0x9800 + 0x900 * (t >> 8)
    return MEM[base + 8 * (t & 255):base + 8 * (t & 255) + 8], MEM[base + 0x800 + (t & 255)]
