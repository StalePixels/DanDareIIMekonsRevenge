"""The colours. A colour is (red, green, blue), 0 to 7 each: what the Next can show.

Layer 2: index 0 is air. 1 to 63 are behind everybody, 64 to 255 in front: the program
gives those the priority bit (src/view/inside.h).
"""
FRONT = 64
BLACK = 255                 # a black that is in front
TRANSPARENT = 227

# The Spectrum's colours, dim and bright, as materials.
DIM = [(0, 0, 0), (1, 1, 4), (4, 0, 1), (4, 1, 4), (1, 4, 2), (1, 4, 5), (5, 4, 1), (4, 5, 5)]
BRIGHT = [(0, 0, 0), (1, 2, 7), (6, 1, 1), (6, 2, 6), (2, 6, 2), (2, 6, 7), (7, 6, 1), (7, 7, 7)]

# What the program itself draws: its place in the palette.
FIXED = {
    64: (7, 7, 7), 65: (7, 6, 3), 66: (7, 2, 1),                    # a shot
    67: (1, 2, 5), 68: (2, 4, 6), 69: (4, 6, 7),                    # lights that change
    70: (7, 7, 3), 71: (7, 5, 0), 72: (5, 3, 0),                    # the energy
    73: (7, 4, 3), 74: (7, 1, 0), 75: (4, 0, 0),                    # when it is low
    76: (1, 1, 2), 77: (0, 0, 1),                                   # and what is gone
    78: (2, 2, 4), 79: (4, 5, 6), 80: (7, 7, 7),                    # stars
    BLACK: (0, 0, 0), TRANSPARENT: (7, 0, 6),
}


def step(c, n):
    """The colour some steps lighter or darker."""
    for _ in range(abs(n)):
        if n > 0:
            c = tuple(min(7, v + (2 if v < 4 else 1)) if max(c) == 7 or v == max(c) else v + 1 for v in c)
        else:
            c = tuple(max(0, v - (2 if v > 4 else 1)) for v in c)
    return c


def mix(a, b, k=0.5):
    return tuple(int(round(x + (y - x) * k)) for x, y in zip(a, b))


def rgb(c):
    return tuple(v * 255 // 7 for v in c)


class Palette:
    """Gives indexes to colours as they come."""

    def __init__(self, fixed=FIXED):
        self.of = {}
        self.colour = dict(fixed)
        self.colour[0] = (0, 0, 0)
        for i, c in fixed.items():
            if i not in (TRANSPARENT, 67, 68, 69):
                self.of.setdefault((c, True), i)
        self.of[(0, 0, 0), False] = 0
        self.next = {False: 1, True: 81}

    def index(self, c, front):
        k = c, front
        if k not in self.of:
            n = self.next[front]
            while n in self.colour:
                n += 1
            if n > (254 if front else FRONT - 1):
                # full: the nearest that is there
                return min((sum((x - y) ** 2 for x, y in zip(c, d)), i) for (d, f), i in self.of.items() if f == front)[1]
            self.next[front] = n + 1
            self.colour[n] = c
            self.of[k] = n
        return self.of[k]

    def flat(self):
        out = []
        for i in range(256):
            out += rgb(self.colour.get(i, (0, 0, 0)))
        return out
