#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original, with its place in the disk image."""
import json
import os

from orig import DISK, FIRST, LAST, MEM, OUT, TOP, pieces
from tables import figure

W = lambda a: MEM[a] | MEM[a + 1] << 8
SIDES = 'abc'


def chain(at, count):
    """[(address of the length, length of the data)] of a chain."""
    out = []
    for _ in range(count):
        out.append((at, W(at)))
        at += 2 + W(at)
    return out, at


def items():
    out = []

    def add(name, kind, first, length, used, **more):
        out.append(dict(id=name, kind=kind, address='0x%04X' % first, pieces=[{'file': 1, 'offset': o, 'length': n} for o, n in pieces(first, length)],
                        used_by=used, **more))

    def raw(name, kind, offset, length, used):
        out.append(dict(id=name, kind=kind, pieces=[{'file': 1, 'offset': offset, 'length': length}], used_by=used))

    disk = open(DISK, 'rb').read()
    raw('disk/head', 'head', 0, 256, 'the disk image')
    at = 256
    for t in range(disk[0x30]):
        size = disk[0x34 + t] * 256
        if not size:
            continue
        raw('disk/track%d' % t, 'head', at, 256, 'the disk image')
        if t == 0:
            raw('loader/boot', 'code', at + 256, 512, 'the +3')
            raw('loader/speedlock', 'scrambled', at + 768, 3584, 'the boot code')
            raw('loader/check', 'scrambled', at + 256 + 8 * 512, 512, 'the protection')
        elif t > 10:
            raw('disk/empty%d' % t, 'empty', at + 256, size - 256, 'nothing')
        elif t == 10:
            raw('disk/empty10', 'empty', at + 256 + 1024, size - 256 - 1024, 'nothing')
        at += size
    out.append(dict(id='loading/screen', kind='screen', pieces=[{'file': 1, 'offset': 5376, 'length': 5120}, {'file': 1, 'offset': 10752, 'length': 1792}],
                    used_by='the loader'))
    raw('loading/rest', 'unused', 12544, 256, 'loaded after the screen, for nothing')
    add('game/unused1', 'unused', 0x6400, 256, 'cleared at the start of a game')
    blocks, end = chain(0x6500, 256)
    for n, (a, size) in enumerate(blocks):
        add('blocks/%02x' % n, 'block', a, 2 + size, 'the rooms')
    add('blocks/end', 'unused', end, 1, 'skipped')
    rooms, end = chain(end + 1, 255)
    for n, (a, size) in enumerate(rooms):
        add('rooms/%02x' % n, 'room', a, 2 + size, 'the way in, and the menus')
    add('game/unused2', 'unused', end, 0x9800 - end, 'nothing')
    for s, side in enumerate(SIDES):
        base = 0x9800 + 0x900 * s
        add('tiles/%s' % side, 'tiles', base, 2048, 'the drawing of a cell at 0xCADE', width_bytes=1, height=8, count=256)
        add('tiles/%s_colours' % side, 'attributes', base + 2048, 256, 'the drawing of a cell at 0xCADE')
    for n in range(62):
        add(figure(n), 'bitmap', 0xB300 + 96 * n, 96, 'the figures at 0xD5F1', width_bytes=4, height=24)
    end = 0xB300 + 96 * 62
    if end < 0xCA40:
        add('game/unused3', 'unused', end, 0xCA40 - end, 'nothing')
    add('code/main', 'code', 0xCA40, 0xF731 - 0xCA40, 'the loader')
    add('tables/dust', 'table', 0xF731, 32, 'the dust at 0xF6B8')
    add('code/end', 'code', 0xF751, 0xF784 - 0xF751, 'the end of the last level')
    add('tables/start', 'table', 0xF784, 0xF804 - 0xF784, 'variables with their first values')
    add('tables/scripts', 'table', 0xF804, 0xF906 - 0xF804, 'figures, shots, things and tiles that move')
    add('tables/rolls', 'table', 0xF906, 0xFA3F - 0xF906, 'tiles that move, panels, crusher, pulses, blasts')
    a = 0xFA3F
    n = 0
    while a < 0xFBEC:
        end = a + 2
        while MEM[end]:
            end += 1
        add('texts/%02d' % n, 'text', a, end + 1 - a, 'the windows at 0xE1D9')
        a, n = end + 1, n + 1
    for name in ('has', 'dan', 'mekon'):
        end = a
        while MEM[end]:
            end += 1
        add('texts/' + name, 'text', a, end + 1 - a, 'the windows at 0xE1D9')
        a = end + 1
    add('tables/levels', 'table', a, 0xFC58 - a, 'levels, lives, force fields, the panel')
    add('game/work', 'unused', 0xFC58, LAST + 1 - 0xFC58, 'cleared at the start')
    return out


if __name__ == '__main__':
    with open(os.path.join(TOP, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items()) + '\n]\n')
