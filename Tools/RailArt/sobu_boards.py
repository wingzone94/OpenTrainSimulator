"""Bilingual station panels and three sets of train displays for the Chiba working.
The station index is the JO order used in StationNumbers.h. All pixels are type
or original artwork. Names and service numbers are not a reproduction of a timetable.
"""
from headboards import Face, destination, curtain, ICE, AMBER, INK, LED_WHITE, RECTS, png
import numpy as np
NAMES=[
    ('久里浜','Kurihama'),('衣笠','Kinugasa'),('横須賀','Yokosuka'),('田浦','Taura'),
    ('東逗子','Higashi-Zushi'),('逗子','Zushi'),('鎌倉','Kamakura'),('北鎌倉','Kita-Kamakura'),
    ('大船','Ofuna'),('戸塚','Totsuka'),('東戸塚','Higashi-Totsuka'),('保土ケ谷','Hodogaya'),
    ('横浜','Yokohama'),('新川崎','Shin-Kawasaki'),('武蔵小杉','Musashi-Kosugi'),('西大井','Nishi-Oi'),
    ('品川','Shinagawa'),('新橋','Shimbashi'),('東京','Tokyo'),('新日本橋','Shin-Nihombashi'),
    ('馬喰町','Bakurocho'),('錦糸町','Kinshicho'),('新小岩','Shin-Koiwa'),('市川','Ichikawa'),
    ('船橋','Funabashi'),('津田沼','Tsudanuma'),('稲毛','Inage'),('千葉','Chiba')]
def alphabet():
    return ''.join(jp+en for jp,en in NAMES)+'CHIBA1234567890'
def paint(glyphs,base):
    sheet=base.copy()
    sheet[256:,:3072]=0
    def patch(x,y,f):
        a=f.finish().round().clip(0,255).astype('u1')
        h,w=a.shape[:2]
        sheet[y-6:y+h+6,x-6:x+w+6]=np.pad(a,((6,6),(6,6),(0,0)),mode='edge')
    def put(key,paint,pitch=1):
        x,y,w,h=RECTS[key];f=Face(glyphs,w,h,pitch=pitch)
        paint(f);patch(x,y,f)
    def side(f):
        f.label('千葉',AMBER,(104,2,102,24),154,1.07)
        f.label('Chiba',(253,168,77),(119,28,72,14),14,1.06)
    put('rapid',lambda f:destination(f,'千葉','Chiba','28'),6)
    put('side217',side,3)
    put('curtain',lambda f:curtain(f,3,'千葉','Chiba'))
    put('side113',lambda f:curtain(f,3,'千葉','Chiba'))
    put('ledrun',lambda f:f.label('1297S',AMBER,(6,3,69,14),38,1.08),4)
    put('run',lambda f:f.label('1297S',ICE,(5,2,62,14),31,1.03),4)
    for i,(jp,en) in enumerate(NAMES):
        f=Face(glyphs,744,228)
        f.light[:]=(220,227,224)
        f.light[:6]=(19,49,83)
        f.light[18:128,37:147]=(24,63,123)
        f.light[151:187]=(32,75,129)
        f.light[187:192]=(61,162,177)
        f.label('JO',ICE,(67,31,49,28),16,1.01)
        f.label('%02d'%(i+1),LED_WHITE,(55,67,75,47),13,1.03)
        w=min(490,len(jp)*82+74)
        f.label(jp,INK,(441-w//2,19,w,77),86 if len(jp)==2 else 30)
        w=min(504,len(en)*19+16)
        f.label(en,(26,52,68),(441-w//2,103,w,32),8)
        if i:f.label(NAMES[i-1][0],ICE,(25,155,32*len(NAMES[i-1][0]),28),23)
        if i+1<len(NAMES):
            w=32*len(NAMES[i+1][0])
            f.label(NAMES[i+1][0],ICE,(682-w,155,w,28),23)
            for k in range(14):f.light[155+k:183-k,695+k*2:698+k*2]=ICE
        patch(12+(i%4)*768,270+(i//4)*256,f)
    png('SobuBoards',sheet)
