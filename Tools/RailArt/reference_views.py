"""Perspectives estimated from the user's three photographs.
No input bitmap or embedded reference is needed to build or render the trains.
The 960 x 640 grid is for comparing silhouettes, not an OEM drawing.
"""
from math import sin, cos
# x of centreline at nose, projected rail height from top, pixels per metre,
# lens standoff in metres, plan angle, eye above rail. Positive here points
# towards Blender +Y, i.e. the near side in the 113 image.
SHOT={
    '113':(352.,583.,122.,36.5,.114,1.066),
    'E217':(741.,605.,117.5,39.75,-.166,1.16),
    'E235':(742.,599.,114.5,39.75,-.173,1.09),
}
def view(series,scale=1.):
    cx,line,ppm,d,a,eye=SHOT[series]
    front=9.695 if series=='113' else 9.763
    pos=(front+d*cos(a),d*sin(a),eye)
    aim=(front,0,eye)
    # Lens shift keeps all upright dimensions in the same reference plane.
    return pos,aim,d*ppm*36./960.*scale,2/3,(480.-cx)/960.,(line-eye*ppm-320.)/960.

def projected(series,y,z,depth=0.):
    cx,line,ppm,d,a,eye=SHOT[series]
    s=d*ppm/(d+cos(a)*depth+sin(a)*y)
    return cx+s*(sin(a)*depth-cos(a)*y),line-eye*ppm+(eye-z)*s
