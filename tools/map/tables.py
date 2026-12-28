#!/usr/bin/env python3
"""Writes gfx/pictures.json from the map of the original."""
import json
import os

from orig import FIRST, LAST, TOP, pieces

KINDS = [('rider', 15), ('mekon', 31), ('treen', 0), ('trooper', 47)]
POSES = ['left0', 'left1', 'left2', 'left3', 'turn0', 'turn1', 'turn2', 'right0', 'right1', 'right2', 'right3',
         'fire_left', 'fire_right', 'ring0', 'ring1', 'front']


def figure(n):
    """The name of figure n."""
    for name, first in sorted(KINDS, key=lambda k: -k[1]):
        if n >= first:
            return 'figures/%02d_%s_%s' % (n, name, POSES[n - first])


def tables():
    pictures = []
    for s, name in enumerate('abc'):
        for half in range(2):
            pictures.append({'id': 'tiles/%s%d' % (name, half), 'region': 'game', 'address': '0x%04X' % (0x9800 + 0x900 * s + 1024 * half),
                             'kind': 'font', 'width_bytes': 1, 'height': 8, 'count': 128, 'sets': ['tiles']})
    for n in range(62):
        pictures.append({'id': figure(n), 'region': 'game', 'address': '0x%04X' % (0xB300 + 96 * n), 'kind': 'bitmap',
                         'width_bytes': 4, 'height': 24, 'sets': ['figures']})
    return {
        'regions': [{'name': 'game', 'page': 48, 'first': '0x%04X' % FIRST,
                     'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in pieces(FIRST, LAST - FIRST + 1)]}],
        'groups': [{'name': 'game', 'region': 'game', 'page': 53, 'pages': 13, 'pictures': ['tiles', 'figures']}],
        'sets': [{'name': 'tiles', 'first': 0, 'count': 256}, {'name': 'figures', 'first': 0, 'count': 256}],
        'pictures': pictures,
        'data': [{'id': 'tables', 'region': 'game', 'address': '0xF730', 'length': 0x528},
                 {'id': 'door', 'region': 'game', 'address': '0xF4A5', 'length': 12}],
    }


if __name__ == '__main__':
    with open(os.path.join(TOP, 'gfx', 'pictures.json'), 'w') as f:
        json.dump(tables(), f, indent=1)
        f.write('\n')
