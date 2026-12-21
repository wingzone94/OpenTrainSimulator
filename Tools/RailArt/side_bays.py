"""Side elevations fitted within the existing aperture and coupling datums.
Measured images and identification limits are listed in docs/Beta5Fleet.md.
Coordinates in metres, x increases towards the cab, z=0 at rail level.
"""
# The cab quarter light and door light have separate sills. None of these
# values are used in door physics, save files or marker positions.
# tip inset, crew-door centre from head, clear door light width, quarter light
# centre from head, quarter width, quarter sill, quarter lintel.
OFFSETS = {
    '113':  (.378, 1.413, .389, .706, .464, 2.477, 3.172),
    'E217': (.514, 1.735, .448, .929, .744, 2.437, 3.073),
    'E235': (.409, 1.807, .458, .882, .842, 2.361, 3.024),
}

def cab_bays(series, front, rear):
    """Sheet start, end, window span, sill, lintel, radius, sash flags."""
    tip, door, clear, nose, width, low, high = OFFSETS[series]
    axis = front - door
    end = front - tip
    old = series == '113'
    # On the E217 the top of the fibreglass return rolls over the glass.
    # Reserve a thin painted lip at the join rather than burying the glass.
    outside = min(front - nose + width/2, end - .029)
    a, b = axis - .383, axis + .379
    assert outside-width > b+.022 and a > rear
    gap = a-rear
    pocket = [(rear+gap*.47, min(.801, gap-.181))] if old else []
    return [
        (rear, a, pocket, 1.966, 2.915, .073, 0),
        (a, b, [(axis, clear)], 2.13 if old else 2.096, 3.046, .049, 0),
        (b, end, [(outside-width/2, width)], low, high, .074 if old else .112, 0),
    ]

def saloon_bays(series, cab, index, count, lo, hi):
    """Return (centre, opening width, transverse bars, vertical mullions)."""
    middle, span = (lo+hi)*.5, hi-lo
    end = index in (0, count)
    if series == '113':
        # An unbroken pocket light on either side of each passenger door.
        # In each bay the two central panes slide vertically.
        if end:
            gaps = span-.245
            if gaps < 1.71:
                return [(middle, min(.925, gaps), 0, ())]
            direction = 1 if index else -1
            return sorted([(middle+direction*.456, min(.988, span-.991), 2, ()),
                    (middle-direction*.572, .739, 0, ())])
        scale = min(1., (span-.142)/4.413)
        return [(middle+offset*scale, width*scale, sash, ())
                for offset,width,sash in ((-1.818,.771,0),(-.641,1.154,2),
                                           (.641,1.154,2),(1.818,.771,0))]
    if end or (cab and index == count-1):
        return [(middle, .806 if series=='E217' else .79, 0, ())]
    width = min(span-.33, 2.143 if series=='E217' else 2.106)
    # E217 has two narrow end panes. The off-centre sliding pane on the
    # E235 is wider and has a single divider.
    bars = (-.314*width, .314*width) if series=='E217' else (.138*width,)
    return [(middle, width, 0, bars)]
