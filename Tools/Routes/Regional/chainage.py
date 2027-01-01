"""Canonical 25 m chainages for a corridor and its reverse.

Rounding each direction independently can put the same station one grid
cell apart: round25(x) + round25(L - x) need not equal round25(L).  The
first direction generated for a corridor is therefore canonical, and the
reverse direction mirrors it against the same rounded total.  This keeps
the canonical direction, the total length, station order and the gaps
between stations unchanged; only reverse-direction positions that were
one cell off move, by exactly that cell.
"""

GRID_M = 25


def rounded_distances(exact):
    """Round exact cumulative distances to the 25 m grid."""
    return [round(x / GRID_M) * GRID_M for x in exact]


def mirrored(canonical):
    """Reverse-direction distances mirroring a canonical direction."""
    total = canonical[-1]
    return [total - x for x in reversed(canonical)]


class Chainages:
    """Remember canonical distances by line geometry.

    A line seen again returns its canonical distances; a line that is the
    exact reverse of one already seen returns the mirror image, never an
    independently rounded set.
    """

    def __init__(self):
        self._by_line = {}

    def for_line(self, line, distances):
        if not distances or distances[0] != 0:
            raise ValueError('distances must start at 0')
        if any(x % GRID_M for x in distances):
            raise ValueError('distances must be on the 25 m grid')
        if any(b < a for a, b in zip(distances, distances[1:])):
            raise ValueError('distances must not decrease')
        key = tuple(line)
        canonical = self._by_line.get(key)
        if canonical is None:
            reverse = self._by_line.get(key[::-1])
            canonical = mirrored(reverse) if reverse is not None else list(distances)
            self._by_line[key] = canonical
        if canonical[-1] != distances[-1]:
            raise ValueError('reverse total differs from canonical total')
        return list(canonical)
