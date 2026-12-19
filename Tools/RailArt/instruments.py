"""Print instrument faces into the existing body UV layout at twice its resolution.
The physical needle and handles remain separate driven actors. The switch legends
and schematic equipment panels are original fixed legends, not live indications.
"""
import numpy as np
from palette import PALETTE
from headboards import load_glyphs, coverage

PLATES=('主回路','補助電源','非常','戸閉','停車','運転','保安装置','切替','電源','指令','予備','警報','照明')
GRAPH=('運転台','車両状態','機器','表示','設定','回路','制御','情報','圧力','電圧','電流','モニタ','空調','系統','車両','表示器','機器配置','操作','案内','種別','速度計','横須賀線','総武線','区間','点検','無線','連結','乗務','制動','記録','発車','閉','車内','入','切','系','機器配置図','案内灯','駅名','着','発','通過','確認','注意','勾配','速度','運転士','線区','停車場','列車','指差','換算','種別','標準','機器設定')
WARM=(238,232,207)
INK=(18,24,30)
BLUE=(10,34,57)
CYAN=(120,229,231)
ORANGE=(246,172,49)
WHITE=(232,241,236)
RED=(200,54,35)
SEA=(34,115,129)
PAPER=(202,200,175)
WIDTH=428
def print_at(dst,gs,text,cx,cy,w,h,color,tracking=0):
    x,y=int(round(cx-w/2)),int(round(cy-h/2))
    a=coverage(gs,text,w,h,tracking)[...,None]
    part=dst[y:y+h,x:x+w]
    assert part.shape==(h,w,3),(text,x,y,w,h,part.shape)
    part+=(np.array(color,dtype='f')-part)*np.minimum(1.,a*1.07)

def meter(c,gs,kind):
    # The two end angles match the simulation's 0 to 140 km/h dial.
    dark=kind=='speed'
    air=kind=='pressure'
    y,x=np.mgrid[0:428,0:428].astype('f')-213.5
    r=np.hypot(x,y)
    a=np.arctan2(x,-y)
    f=(a+2.33)/4.66
    color=(226,233,218) if dark else (21,23,27)
    base=np.array((12,20,26) if dark else (191,191,175),dtype='f')
    c[:]=base*(.9+.075*(y/208)-.22*np.clip((r-154.)/48.,0,1))[...,None]
    c[(r>202.)]=(20,25,26)
    if dark:
        c[(r>181)&(r<196)&(abs(a)<2.35)]=(24,72,96)
        c[(r>180)&(r<=184)&(abs(a)<2.35)]=(74,159,190)
    for rad in (194.,198.):
        c[abs(r-rad)<.94]=color
    c[(r>188.)&(r<195.)&(a>1.657)&(a<2.333)]=RED
    for step,inner,thick in ((70,168,1.0),(14,157,1.5),(7,151,2.6)):
        idx=np.round(f*step)
        c[(r>inner)&(r<185)&(idx>=0)&(idx<=step)&(abs(f*step-idx)<thick*step/(4.66*170.))]=color
    for j in range(8):
        theta=-2.33+4.66*j/7
        label=str(j if air else j*20)
        print_at(c,gs,label,214+122*np.sin(theta),214-122*np.cos(theta),len(label)*18,28,color,5)
    if air:
        c[(r>71)&(r<73)&(abs(a)<2.34)]=(142,44,28)
        for j in range(6):
            theta=-2.33+4.66*j/5
            print_at(c,gs,str(j*2),214+55*np.sin(theta),214-55*np.cos(theta),10 if j<5 else 19,14,(122,42,28))
        print_at(c,gs,'×100 kPa',214,282,109,19,color)
    else:
        print_at(c,gs,'km/h',214,267,80,22,color,2)
        c[300:332,160:268]=(17,26,32)
        print_at(c,gs,'SPEED',214,316,79,15,WHITE,14)
        print_at(c,gs,'速度計',214,162,59,18,color)
    for sx in [-1,1]:
        d=np.hypot(x-sx*56,y-125)
        c[d<8]=INK;c[(d<6)&(d>3)]=(120,118,103)
    # A subdued reflection of the instrument hood and outer crystal.
    c[:]+=np.clip((132.-y+x*.32)/310.,0.,1.)[...,None]*np.array((6,10,13))
    c[:]*=(1.-.48*np.clip((r-176.)/27.,0,1)**2)[...,None]

def status(c,gs,aux):
    c[:]=(9,21,32)
    c[2:49,2:-2]=(17,61,84)
    c[47:50]=(41,156,181)
    print_at(c,gs,'機器配置図' if not aux else '機器設定',76,25,120,29,WHITE)
    print_at(c,gs,'MONITOR',339,26,128,20,CYAN,12)
    if aux:
        for group in range(2):
            x=15+group*206
            c[64:340,x:x+192]=(10,42,54)
            print_at(c,gs,'電圧' if group==0 else '電流',x+49,95,52,28,WHITE)
            for k in range(6):
                py=141+k*31
                c[py:py+1,x+7:x+183]=(72,95,107)
            for k in range(6):
                l=x+15+k*28
                c[135:297,l:l+14]=(13,21,37)
                for i in range(10):
                    color=(49,174,161) if not group else (199,154,77)
                    c[285-i*15:295-i*15,l+2:l+12]=color if i<(4+(k*7+3)%5) else (27,62,71)
                print_at(c,gs,str(k+1),l+7,315,11,15,WHITE)
    else:
        for k,word in enumerate(('運転台','主回路','制動','空調','案内灯')):
            y=69+k*57
            c[y:y+48,9:108]=(28,53,72)
            print_at(c,gs,word,58,y+24,len(word)*19,23,WHITE)
            for j in range(5):
                x=117+61*j
                c[y:y+48,x:x+54]=(34,70,82)
                c[y+2:y+46,x+2:x+52]=(16,39,54)
                c[y+12:y+35,x+8:x+11]=CYAN
                print_at(c,gs,('A','B','C','D','E')[k]+str(j+1),x+31,y+24,27,16,(146,216,194))
    for k,word in enumerate(('車両','無線','機器','設定','点検')):
        x=6+k*84
        c[365:422,x:x+77]=SEA if k==2 else (24,52,70)
        print_at(c,gs,word,x+38,393,45,25,WHITE)
    c[::3]*=.89

def card(c,gs):
    c[:]=PAPER
    c[:47]=[180,189,183]
    print_at(c,gs,'運転士  確認',93,30,137,22,INK)
    print_at(c,gs,'横須賀線',326,31,106,21,INK)
    c[62:66,16:411]=INK
    for j,t in enumerate(('指差','確認','操作')):
        print_at(c,gs,t,75+134*j,85,58,22,INK)
    for q in (17,140,287,407): c[65:386,q:q+2]=INK
    for j,t in enumerate(('速度計','戸閉','無線','制動','電圧','照明','連結')):
        y=107+j*40
        c[y:y+1,18:407]=INK
        print_at(c,gs,t,76,y+19,len(t)*19,19,INK)
        print_at(c,gs,'点検',215,y+19,39,18,(39,65,60))
        c[y+10:y+26,339:357]=(43,53,55)
        c[y+12:y+24,341:355]=PAPER
    c[385:387,18:407]=INK
    print_at(c,gs,'OPEN TRAIN',332,404,133,12,INK,16)

def annunciator(c,gs):
    # 5 by 3 pad. The individual legends share the same material draw.
    c[:]=INK
    for i,t in enumerate(PLATES):
        x,y=i%5*85,i//5*142
        c[y+4:y+138,x+3:x+82]=(162,176,169) if i not in (3,8) else (253,170,43) if i==3 else (99,212,171)
        print_at(c,gs,t,x+42,y+71,69 if len(t)>2 else 57,56,INK)
    print_at(c,gs,'km/h',297,355,60,39,WHITE)

def repaint(base,exe,font):
    gs=load_glyphs(exe,font,extra=''.join(GRAPH+PLATES)+' ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789×/kmhPa')
    out=np.repeat(np.repeat(base,2,0),2,1)
    # Retain independent UV padding for the BC of each gauge.
    for name in ('analogue','speed','pressure','lcd','monitor','schedule'):
        bit=np.empty((428,428,3),dtype='f')
        if name in ('analogue','speed','pressure'):meter(bit,gs,name)
        elif name=='schedule':
            card(bit,gs)
            page=bit.copy()
            annunciator(bit,gs)
            from headboards import rescale
            reduced=lambda img,n:rescale(img.reshape(428,-1),n).reshape(n,428,3)
            bit[262:]=reduced(bit,166)
            bit[:250]=reduced(page,250)
            bit[250:262]=INK
        else:status(bit,gs,name=='monitor')
        i=list(PALETTE).index(name)
        y,x=i//8*512,i%8*512
        out[y:y+512,x:x+512,:3]=np.pad(np.clip(bit,0,255),((42,42),(42,42),(0,0)),mode='edge')
    return out
