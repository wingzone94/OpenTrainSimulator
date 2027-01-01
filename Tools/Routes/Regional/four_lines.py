"""RC4 regional working roster. Keep old service slots stable for the selection screen."""
import re

# Departure minute and era are independent of the rolling stock. These are
# playable timetables, not a claim that trains of different eras met each other.
starts={'q2':557,'q3':833,'q4':1068,'q5':860,'qc':641,'qe':900}
names={'京葉線','武蔵野線','ほくほく線','大糸線'}
def line_names(text):
    for name in names:
        text=text.replace(name+'（試走）',name)
    return text.replace("旧北陸本線（試走）","旧北陸本線（架空直通）")

def timetable(rows):
    result=[]
    destinations={}
    def add(key,j,model,title,minute):
        result.append('{Route::Pilot%s,stock(data::TrainSeries::Series%s),"%s",%d,"svc_b3_%s_%d","%s"},'%
                      (key.upper(),model,destinations[key],minute,key,j,title))
    for line in rows:
        key,j=re.search(r'"svc_b3_(\w\w)_(\d+)"',line).groups()
        j=int(j)
        dest,title=line.split('"')[1::4]
        destinations[key]=dest
        route=int(key[1],36)
        model=line.split('TrainSeries::Series')[1].split(')')[0]
        minute=starts.get(key,390)+j*45
        if key[0]=='z':
            if route>=32:
                if route<34:
                    model,title='521_Hokuriku','普通（架空直通）'
                else:
                    model=('681','485','485','EF81_24','EF81_24','683_8000')[j]
                    name=('しらさぎ','雷鳥','北越','日本海','トワイライトエクスプレス','サンダーバード')[j]
                    title=('寝台特急' if j in (3,4) else '特急')+name+'（架空）'
                add(key,j,model,title,minute)
                continue
            if 14<=route<28:
                title=title.removeprefix('試走・')
                if route in (16,17):model,title='KiHa120','普通'
                if route in (18,19) and j:model,title='201_Yamatoji','普通（旧型）'
                if route in (22,23):
                    model,title='KiHa75','急行かすが（復刻）'
                    minute=535 if route==22 else 1036
                add(key,j,model,title,minute)
                continue
            if route>=28:
                result.append(line)
                continue
            if route<4:title=title.removeprefix('試走・')
            elif route<6:
                model=('209_Keiyo','E233_1000','103_Keiyo','201_Keiyo')[j]
                title=('各駅停車','各駅停車（架空）','各駅停車（旧型）','各駅停車（旧型）')[j]
            else:
                model={'E231_0':'E231_Musashino','205_Yokohama':'205_Musashino','209_500':'209_Musashino'}.get(model,model)
                title=('各駅停車（旧型）' if j else '各駅停車') if route<8 else '快速むさしのドリーム（復刻）' if route<10 else 'むさしの号' if route<12 else '海浜幕張直通'
        elif route<4:
            model='HK100'
            title='普通' if route<2 else '超快速スノーラビット（復刻）'
        elif route<6:model,title='681','特急はくたか（復刻）'
        elif route<8:model,title=('211_Nagano' if j else 'E127_100'),'普通'
        elif route<10:model,title='KiHa120','普通'
        else:title='特急あずさ（旧型）' if j else '特急あずさ'
        add(key,j,model,title,minute)
    assert len(result)==78
    # Append only. Slots 401–410. Never shift an existing selection.
    for key in ('q4','q5'):add(key,1,'683_8000','特急はくたか（復刻）',starts[key]+60)
    for key in ('q8','q9'):add(key,1,'KiHa52','普通（復刻）',525)
    for key in ('z4','z5'):add(key,4,'E233_5000','各駅停車',570)
    for key in ('z4','z5'):add(key,5,'205_Keiyo','各駅停車（旧型）',615)
    for key in ('z8','z9'):add(key,1,'E231_Musashino','各駅停車・東京直通',480)
    for j,model in enumerate(('413','475','415_800'),1):
        for key in ('zw','zx'):add(key,j,model,'普通（架空・旧型）',390+45*j)
    for key in ('zy','zz'):add(key,6,'489','特急白山（架空）',660)
    for key in ('zy','zz'):add(key,7,'285','寝台特急（架空・交直流改造）',1260)
    return result
