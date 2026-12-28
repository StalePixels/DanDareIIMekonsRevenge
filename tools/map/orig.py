"""The memory of the original as its disk loader leaves it, with the place in the
disk image of every byte.

The loader reads the loading screen from track 1 on, and then the game from track
2, sector 3 on. The game's bytes on the disk are plain. They load at 0x6000 and
then move to 0x6400 to 0xFFFF, where the game runs, from 0xCA40.
"""
import os

TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
DISK = os.path.join(TOP, 'original', "Dan Dare II - Mekon's Revenge.dsk")
OUT = os.path.join(TOP, 'build', 'map')
FIRST, LAST = 0x6400, 0xFFFF
START = 0xCA40


def place(address):
    """The offset in the disk image of a byte of the game."""
    n = address - FIRST + 5 * 1024 + 2 * 1024           # from track 1, sector 1
    return 0x1400 + n // 5120 * 0x1500 + 0x100 + n % 5120


def pieces(address, length):
    """[(offset, length)] in the disk image."""
    out = []
    for a in range(address, address + length):
        p = place(a)
        if out and out[-1][0] + out[-1][1] == p:
            out[-1][1] += 1
        else:
            out.append([p, 1])
    return [tuple(p) for p in out]


def load():
    disk = open(DISK, 'rb').read()
    m = bytearray(65536)
    for a in range(FIRST, LAST + 1):
        m[a] = disk[place(a)]
    return m


MEM = load()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, 'mem.bin'), 'wb').write(MEM)
