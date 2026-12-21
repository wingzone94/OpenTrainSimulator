"""N700 lead-car stations in metres. Drawing dimensions bound the loft.
Intermediate sections, cut lines and lens contours are photographic estimates.
"""
from bisect import bisect_right


def _column(xs, ys):
    # Shape-preserving cubic. A local extremum must have a level tangent,
    # especially at the junction with the constant-section passenger saloon.
    dx = [b-a for a,b in zip(xs, xs[1:])]
    slopes = [(b-a)/d for a,b,d in zip(ys, ys[1:], dx)]
    tangents = [slopes[0]]
    for i, (a,b) in enumerate(zip(slopes, slopes[1:])):
        p, q = dx[i], dx[i+1]
        tangents.append(0. if a*b<=0. else (3.*(p+q))/((p+2.*q)/a+(2.*p+q)/b))
    tangents.append(slopes[-1])
    def at(i, t):
        a = t*t*(3.-2.*t)
        return (1.-a)*ys[i]+a*ys[i+1]+dx[i]*t*(1.-t)*((1.-t)*tangents[i]-t*tangents[i+1])
    return at


class Nose:
    """+x toward the head. The sill seam stays horizontal on the flanks."""
    def __init__(self, supreme):
        self.supreme = supreme
        # x, half width, underside, crown, upper edge of nose fairing,
        # underside break. A broader shoulder and second high point on the S.
        self.knots = (
            (-13.505,1.591,.40,3.48,2.50,.99),(-13.345,1.68,.30,3.60,2.58,1.08),
            (3.5,1.68,.30,3.60,2.58,1.08),(5.10,1.68,.30,3.56,2.56,1.08),
            (5.99,1.68,.30,3.49,2.45,1.08),(6.90,1.669,.30,3.39,2.23,1.08),
            (7.96,1.65,.30,3.19,2.037,1.08),(9.12,1.633,.30,2.79,1.952,1.08),
            (10.32,1.611 if supreme else 1.575,.31,2.44,1.90,1.08),
            (11.55,1.566 if supreme else 1.49,.322,2.23,1.827,1.08),
            (12.24,1.477 if supreme else 1.36,.354,2.091,1.70,1.08),
            (12.81,1.286 if supreme else 1.17,.413,1.946,1.57,1.08),
            (13.19,.951 if supreme else .868,.535,1.773,1.444,1.08),
            (13.49,.564,.725,1.576,1.318,1.08),(13.625,.278,.92,1.364,1.209,1.08),
            (13.675,.044,1.068,1.129,1.102,1.08))
        self.xs = [r[0] for r in self.knots]
        self.columns = [_column(self.xs, y) for y in list(zip(*self.knots))[1:]]

    def sample(self, x):
        i = min(len(self.xs)-2, max(0, bisect_right(self.xs, x)-1))
        t = min(1., max(0., (x-self.xs[i])/(self.xs[i+1]-self.xs[i])))
        return tuple(f(i,t) for f in self.columns)

    def cuts(self,lod):
        for a,b in zip(self.xs,self.xs[1:]):
            n = 1 if b<=3.5 else (5,3,1)[lod]
            for j in range(n):
                yield a+(b-a)*j/n
        yield self.xs[-1]

    def section(self, x):
        w, floor, top, edge, sill = self.sample(x)
        d = max(0., min(1., (x-5.98)/2., (13.47-x)/1.0))
        # The passenger side is straight below the eaves. Ahead of the
        # crew door the windshield narrows between raised cheek ridges.
        delta = (.112 if self.supreme else .026)*d
        s = [(0.,top),(.28,top-.027*(top-edge)),
             (.48,top-(.082+.16*d)*(top-edge)),
             (.62,top-(.132+.54*d)*(top-edge)),
             (.735,top-(.182+.70*d)*(top-edge)),
             (.83,top-(.238+.55*d)*(top-edge)+delta*.62),
             (.90,top-(.329+.36*d)*(top-edge)+delta),
             (.962,top-(.509+.42*d)*(top-edge)+delta*.48),
             (.992,top-(.718+.282*d)*(top-edge)),
             (1.,edge),(.997,.52*edge+.48*sill),(.987,sill),
             (.951,.59*sill+.41*floor),(.855,floor+.083*(sill-floor)),(.71,floor)]
        return [(u*w,z) for u,z in s]

    def upper(self,x,u,offset=0.):
        # u is a fraction of local half-width, positive or negative.
        assert abs(u)<=1.
        s=self.section(x)
        for (y,a),(yy,b) in zip(s,s[1:]):
            v=abs(u)*s[9][0]
            if v<=yy:
                return x, (-v if u<0. else v), a+(v-y)*(b-a)/(yy-y)+offset
        raise ValueError((x,u))
