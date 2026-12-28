#!/usr/bin/env python3
"""Decodes every item of map.json from the disk image, to build/map/. It stops at an item
that is not right, and lists the bytes of the disk image that are in no item."""
import json
import os
import sys

sys.dont_write_bytecode = True
from orig import DISK, OUT, TOP  # noqa: E402

DATA = open(DISK, 'rb').read()
SPECTRUM = [(0, 0, 0), (0, 0, 1), (1, 0, 0), (1, 0, 1), (0, 1, 0), (0, 1, 1), (1, 1, 0), (1, 1, 1)]


def fail(i, why):
    sys.exit('%s: %s' % (i['id'], why))


def body(i):
    out = b''
    for p in i['pieces']:
        if p['offset'] + p['length'] > len(DATA):
            fail(i, 'outside the file')
        out += DATA[p['offset']:p['offset'] + p['length']]
    return out


def png(name, w, h, dot):
    from PIL import Image
    im = Image.new('RGB', (w, h))
    im.putdata([dot(x, y) for y in range(h) for x in range(w)])
    path = os.path.join(OUT, name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def colour(a, ink):
    c = SPECTRUM[a & 7 if ink else a >> 3 & 7]
    return tuple(v * (255 if a & 64 else 192) for v in c)


def main():
    items = json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json')))
    owner = [None] * len(DATA)
    by = {}
    texts = []
    for i in items:
        if i['id'] in by:
            fail(i, 'twice in the map')
        by[i['id']] = i, body(i)
        for p in i['pieces']:
            for o in range(p['offset'], p['offset'] + p['length']):
                if owner[o]:
                    fail(i, 'has bytes of ' + owner[o])
                owner[o] = i['id']
    used = set()
    for i, b in by.values():
        kind = i['kind']
        if kind in ('block', 'room') and b[0] + 256 * b[1] != len(b) - 2:
            fail(i, 'the length is not that of the record')
        if kind == 'block':
            at = 2
            while at < len(b):
                at += 2 if b[at] == 0 else 3 if b[at] == 5 else 1
            if at != len(b):
                fail(i, 'the last run goes on into the next block')
        elif kind == 'room':
            if (len(b) - 2) % 3:
                fail(i, 'not whole entries')
            for at in range(2, len(b), 3):
                name = 'rooms/%02x' % b[at + 1] if b[at] == 0xFF else 'blocks/%02x' % b[at]
                if name not in by or len(by[name][1]) == 2:
                    fail(i, 'needs %s, which is empty' % name)
                used.add(name)
        elif kind == 'bitmap':
            w = i['width_bytes']
            png(i['id'], 8 * w, i['height'], lambda x, y: (255,) * 3 if b[y * w + x // 8] >> (7 - x % 8) & 1 else (0, 0, 60))
        elif kind == 'tiles':
            a = by[i['id'] + '_colours'][1]
            png(i['id'], 128, 128, lambda x, y: colour(a[y // 8 * 16 + x // 8], b[(y // 8 * 16 + x // 8) * 8 + y % 8] >> (7 - x % 8) & 1))
        elif kind == 'screen':
            png(i['id'], 256, 192, lambda x, y: colour(b[6144 + y // 8 * 32 + x // 8], b[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x // 8] >> (7 - x % 8) & 1))
        elif kind == 'text':
            if b[-1] or 0 in b[2:-1]:
                fail(i, 'does not end with its only 0')
            texts.append('%s %r' % (i['id'], b))
        elif kind == 'empty' and set(b) != {0xE5}:
            fail(i, 'is not empty')
    open(os.path.join(OUT, 'texts.txt'), 'w').write('\n'.join(texts) + '\n')
    print(len(items), 'items are right')
    for g in ('blocks', 'rooms'):
        idle = [n[len(g) + 1:] for n, (i, b) in by.items() if n.startswith(g + '/') and i['kind'] != 'unused' and len(b) > 2 and n not in used]
        if g == 'blocks':
            print('blocks that no room names (the code does for some):', ' '.join(idle))
    start = None
    for o in range(len(DATA) + 1):
        free = o < len(DATA) and owner[o] is None
        if free and start is None:
            start = o
        elif not free and start is not None:
            print('in no item: %d to %d' % (start, o - 1))
            start = None


if __name__ == '__main__':
    main()
