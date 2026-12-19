"""Three sets of train displays for the Chiba and Kurihama workings.
Platform signs are built separately by platform_panels.py. All pixels are type
or original artwork. Names and service numbers are not a reproduction of a timetable.
"""
from headboards import Face, destination, curtain, ICE, AMBER, INK, LED_WHITE, RECTS, png
import numpy as np
def alphabet():
    return '千葉ChibaCHIBA久里浜KurihamaKURIHAMA1234567890'
def paint(glyphs,base,record=None):
    if not record:
        sheet=base.copy()
        sheet[256:,:3072]=0
    def patch(x,y,f):
        a=f.finish().round().clip(0,255).astype('u1')
        h,w=a.shape[:2]
        sheet[y-6:y+h+6,x-6:x+w+6]=np.pad(a,((6,6),(6,6),(0,0)),mode='edge')
    def put(key,paint,pitch=1):
        x,y,w,h=RECTS[key]
        if record:
            paint(record(key,row,x,y+row*256,w,h,pitch))
            return
        f=Face(glyphs,w,h,pitch=pitch)
        paint(f);patch(x,y+row*256,f)
    for row,(jp,en,number) in enumerate([
        ('千葉','Chiba','1297S'),('久里浜','Kurihama','1298S')]):
        def side(f):
            f.label(jp,AMBER,(104,2,102,24),154 if not row else 52,1.07)
            f.label(en,(253,168,77),(101,28,108,14),14,1.06)
        put('rapid',lambda f:destination(f,jp,en),6)
        put('side217',side,3)
        put('curtain',lambda f:curtain(f,3,jp,en))
        put('side113',lambda f:curtain(f,3,jp,en))
        put('ledrun',lambda f:f.label(number,AMBER,(6,3,69,14),38,1.08),4)
        put('run',lambda f:f.label(number,ICE,(5,2,62,14),31,1.03),4)
    if not record:png('SobuBoards',sheet)
