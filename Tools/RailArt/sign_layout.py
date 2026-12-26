"""Normalized UV contract between the body generator and the UE4 headboard material.

Top-origin pixels in the unpacked sign face. Leave a gutter for mip filtering.
The right quarter holds fixed plates and the dedicated G1 local blinds.
"""
WIDTH, HEIGHT, STEP = 4096, 2048, 256
RECTS = {
    'rapid':    (  12,  20, 1260, 210),  # 210 x 35 physical emitters
    'curtain':  (1292,  12,  812, 232),  # printed destination roll
    'side217':  (2124,   8,  930, 135),
    'train113': (2124, 156,  280,  88),
    'ledrun':   (2424, 160,  324,  80),
    'run':      (2768, 164,  288,  72),
    'line217':  (3100,  20,  976, 208),
    'unit':     (3100, 274,  372, 184),
    'set235':   (3504, 272,  560, 200),
    'set113':   (3100, 496,  464, 236),
    'unit4':    (3590, 503,  434, 98),
    'set4':     (3590, 616,  434, 142),
    'route113': (3084, 780,  812, 232),  # fixed Yokosuka-Sobu through service
    'side113':  (3084,1036,  812, 232),  # UV tag for display on the side
    'tokyo':    (3084,1810,  840, 140),
    'tokyo_run':(3450,1712,  288,  72),
    'ofuna':    (3084,1548,  840, 140),  # 210 x 35 emitters on the Ofuna local
    'ofuna_run':(3084,1712,  288,  72),
    'zushi':    (3084,1292,  812, 232),  # G1 side destination
}

def rect(key, page=0):
    if not 0 <= page < HEIGHT // STEP:
        raise ValueError('invalid page')
    x, y, w, h = RECTS[key]
    return x, y + (STEP*page if x < 3*WIDTH//4 else 0), w, h

def mark(m, key, c, w, h, axis='x', sg=1, rake=0., bow=None):
    x, y, z = c
    l, t, a, b = rect(key)
    u, v = l/WIDTH, (l+a)/WIDTH
    lo, hi = 1-(t+b)/HEIGHT, 1-t/HEIGHT
    if bow is not None:
        # A sheet that follows the plan curve of a bowed front, x = -bow*y*y.
        n = 6
        def curved(i, j):
            yy = y-i*w
            return x+rake*j*h-bow*(yy*yy-y*y), yy, z+j*h
        for k in range(n):
            a0, a1 = k/n, (k+1)/n
            p0, p1 = u+(v-u)*a0, u+(v-u)*a1
            m.face([curved(a0-.5,-.5), curved(a0-.5,.5), curved(a1-.5,.5), curved(a1-.5,-.5)],
                   'Display',[(p0,lo),(p0,hi),(p1,hi),(p1,lo)])
        return
    def point(i, j):
        if axis == 'x':
            return x+rake*j*h, y-i*w*sg, z+j*h
        if axis == 'y':
            return x+i*w*sg, y+rake*j*h, z+j*h
        raise ValueError(axis)
    pts = [point(-.5,-.5), point(-.5,.5), point(.5,.5), point(.5,-.5)]
    m.face(pts,'Display',[(u,lo),(u,hi),(v,hi),(v,lo)])
