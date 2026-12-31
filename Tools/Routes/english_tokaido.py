"""Add Latin spellings of the Tokaido, San'yo, Sagami and Tsurumi stations to
EnglishNames.inl, long vowels with macrons. Usage: english_tokaido.py"""
import re,sys
from pathlib import Path
here=Path(__file__).resolve().parent;sys.path[:0]=[str(here)]
import tokaido as T,sagami,kosei,johoku
def latin(k):
    o='おこそとのほもよろごぞどぼぽょ';u='うくすつぬふむゆるぐずぶゅ';out='';dbl=False;M=dict(zip('aiueo','āīūēō'))
    for i,c in enumerate(k):
        p=k[i-1] if i else ''
        if c=='っ':dbl=True;continue
        if c in T.SMALL:
            v=T.SMALL[c];out=out[:-1]+(v[1:] if out.endswith(('sh i'.replace(' ',''),'chi','ji')) else v);continue
        if (c=='う' and p and p in o+u or c=='お' and p and p in o) and k[i-1:i+2] not in ('のうら','のうえ'):
            out=out[:-1]+M[out[-1]];continue
        s=T.ROMA[c]
        if dbl:s=('t' if s[0]=='c' else s[0])+s;dbl=False
        if p=='ん' and s[0] in 'aiueoy':s="'"+s
        out+=s
    return out
CUT=('ひがし','にし','みなみ','しん','きた','みかわ','おうみ','おわり','びんご','あき','せっつ','はりま','こうなん','むさし','ひめじ')
WHOLE={'しながわ','しんばし','にしのみや','あきなかの','しのはら','おうみながおか','きたちがさき'}
def name(ja,k):
    fixed={'おわりほしのみや':'Owari-Hoshinomiya','じぇいあーるなんば':'JR-Namba','ひえいざんさかもと':'Hieizan-Sakamoto','おごとおんせん':'Ogoto-Onsen','とうぶしじょうまえ':'Tōbushijō-mae','かわちかたかみ':'Kawachi-Katakami','やまとこいずみ':'Yamato-Koizumi','じぇいあーるそうじじ':'JR-Sōjiji','しんばし':'Shimbashi','なんば':'Namba','みやうちくしど':'Miyauchi-Kushido','すまかいひんこうえん':'Suma-Kaihinkōen','さくらしゅくがわ':'Sakura-Shukugawa','むかいなだ':'Mukainada','てんじんがわ':'Tenjingawa'}
    if k in fixed:return fixed[k]
    for p in CUT:
        rest=k[len(p):]
        if k.startswith(p) and len(rest)>1 and k not in('しながわ','にしのみや','しんばし','あきた'):
            return latin(p).capitalize()+'-'+latin(rest).capitalize()
    return latin(k).capitalize()
def main():
    f=here.parents[1]/'Source/OTGame/Private/Drive/EnglishNames.inl';s=f.read_text()
    have=set(re.findall(r'\{"([^"]+)"',s));add=[]
    rows=[(a,k) for a,k,_ in T.stations()]+[(l[0],l[1]) for x in sagami.LINES+kosei.LINES+johoku.LINES for l in sagami.rows(x[5])]
    import city_tables
    CITY={'よよぎはちまん':'Yoyogi-Hachiman','よよぎうえはら':'Yoyogi-Uehara','せたがやだいた':'Setagaya-Daita','ちとせふなばし':'Chitose-Funabashi','そしがやおおくら':'Soshigaya-Ōkura','せいじょうがくえんまえ':'Seijōgakuen-mae','いずみたまがわ':'Izumi-Tamagawa','むこうがおかゆうえん':'Mukōgaoka-Yūen','よみうりらんどまえ':'Yomiuri-Land-mae','しんゆりがおか':'Shin-Yurigaoka','たまがわがくえんまえ':'Tamagawagakuen-mae','さがみおおの':'Sagami-Ōno','おだきゅうさがみはら':'Odakyū Sagamihara','そうぶだいまえ':'Sōbudai-mae','ほんあつぎ':'Hon-Atsugi','あいこういしだ':'Aikō-Ishida','つるまきおんせん':'Tsurumaki-Onsen','とうかいだいがくまえ':'Tōkaidaigaku-mae','しんまつだ':'Shin-Matsuda','ひがしりんかん':'Higashi-Rinkan','ちゅうおうりんかん':'Chūō-Rinkan','みなみりんかん':'Minami-Rinkan','こうざしぶや':'Kōza-Shibuya','むつあいにちだいまえ':'Mutsuai-Nichidaimae','ふじさわほんまち':'Fujisawa-Hommachi','ほんくげぬま':'Hon-Kugenuma','くげぬまかいがん':'Kugenuma-Kaigan','かたせえのしま':'Katase-Enoshima','しょうなんだい':'Shōnandai','おだきゅうながやま':'Odakyū Nagayama','おだきゅうたませんたー':'Odakyū Tama-Center','よよぎこうえん':'Yoyogi-kōen','めいじじんぐうまえ':'Meiji-jingūmae','おもてさんどう':'Omote-sandō','こっかいぎじどうまえ':'Kokkai-gijidōmae','にじゅうばしまえ':'Nijūbashimae','しんおちゃのみず':'Shin-ochanomizu','にしにっぽり':'Nishi-Nippori','きたせんじゅ':'Kita-Senju','みなみせんじゅ':'Minami-Senju','きたまつど':'Kita-Matsudo','しんまつど':'Shin-Matsudo','きたこがね':'Kita-Kogane','みなみかしわ':'Minami-Kashiwa','きたかしわ':'Kita-Kashiwa','さつきだい':'Satsukidai','おおいそ':'Ōiso','さんぐうばし':'Sangūbashi','ひがしきたざわ':'Higashi-Kitazawa','みなみしんじゅく':'Minami-Shinjuku','しもきたざわ':'Shimo-Kitazawa','はるひの':'Haruhino','にしおおい':'Nishi-Ōi',
        'たかなわげーとうぇい':'Takanawa Gateway','さいたましんとしん':'Saitama-Shintoshin','おちゃのみず':'Ochanomizu','かつぬまぶどうきょう':'Katsunuma-Budōkyō','すずらんのさと':'Suzuran-no-Sato',
        'はちおうじみなみの':'Hachiōji-Minamino','いさわおんせん':'Isawa-Onsen','かいやまと':'Kai-Yamato','しなのまち':'Shinanomachi','しなのざかい':'Shinano-Sakai','みさかもと':'Mino-Sakamoto','みのさかもと':'Mino-Sakamoto',
        'きそふくしま':'Kiso-Fukushima','きそひらさわ':'Kiso-Hirasawa','みやのこし':'Miyanokoshi','ふなばしにちだいまえ':'Funabashi-Nichidaimae','やちよみどりがおか':'Yachiyo-Midorigaoka','やちよちゅうおう':'Yachiyo-Chūō',
        'とうようかつただい':'Tōyō-Katsutadai','もんぜんなかちょう':'Monzen-Nakachō','ばらきなかやま':'Baraki-Nakayama','しもうさなかやま':'Shimōsa-Nakayama','けみがわ':'Kemigawa','しんけみがわ':'Shin-Kemigawa','まくはりほんごう':'Makuharihongō',
        'もとやわた':'Moto-Yawata','あきかわ':'Akikawa','あきはばら':'Akihabara','にしじょう':'Nishijō','みどりこ':'Midoriko','たかおの':'Takaono','こうえんじ':'Kōenji','こうぞうじ':'Kōzōji','しんりょう':'Jinryō'}
    rows+=[(n,k) for key in city_tables.LINES for n,k,_,_ in city_tables.stations(key)]
    for ja,k in rows:
        if k in CITY and ja not in have:have.add(ja);add.append((ja,CITY[k]));continue
        if ja not in have:have.add(ja);add.append((ja,name(ja,k)))
    lines=[('小田急線','Odakyū Line'),('小田急小田原線','Odakyū Odawara Line'),('小田急江ノ島線','Odakyū Enoshima Line'),('小田急多摩線','Odakyū Tama Line'),('千代田線','Chiyoda Line'),('千代田線・常磐線各駅停車','Chiyoda & Jōban Local Lines'),('常磐線（各駅停車）','Jōban Line (Local)'),('常磐線（快速）','Jōban Line (Rapid)'),('常磐線快速','Jōban Rapid Line'),('常磐線','Jōban Line'),('山手貨物線','Yamanote Freight Line'),('東海道貨物線','Tōkaidō Freight Line'),('琵琶湖線（東海道線）','Biwako (Tōkaidō) Line'),('JR京都線（東海道線）','JR Kyōto (Tōkaidō) Line'),('JR神戸線（東海道線）','JR Kōbe (Tōkaidō) Line'),('琵琶湖線・JR京都線・JR神戸線（東海道線）','Biwako, Kyōto & Kōbe Lines'),
        ('山手線','Yamanote Line'),('横浜線','Yokohama Line'),('中央線','Chūō Line'),('中央線快速','Chūō Rapid Line'),('中央線（快速）','Chūō Rapid Line'),('中央線（各駅停車）','Chūō Line (Local)'),('中央本線','Chūō Main Line'),('中央東線','Chūō Main Line (East)'),('中央西線','Chūō Main Line (West)'),
        ('篠ノ井線','Shinonoi Line'),('青梅線','Ōme Line'),('中央・総武線（各駅停車）','Chūō-Sōbu Line'),('総武線（各駅停車）','Sōbu Line (Local)'),('東西線','Tōzai Line'),('東葉高速線','Tōyō Rapid Line'),('南武支線','Nambu Branch Line'),('南武線','Nambu Line')]
    lines.extend([('関西本線','Kansai Main Line'),('大和路線（関西本線）','Yamatoji Line (Kansai Main Line)')])
    for ja,en in lines:
        if ja not in have:have.add(ja);add.append((ja,en))
    for ja,en in (('東海道線','Tōkaidō Line'),('山陽本線','San\'yō Main Line'),('琵琶湖線・JR京都線・JR神戸線','Biwako, Kyōto & Kōbe Lines'),('琵琶湖線','Biwako Line'),('JR京都線','JR Kyōto Line'),('JR神戸線','JR Kōbe Line'),('相模線','Sagami Line'),('湖西線','Kosei Line'),('城北線','Johoku Line'),('大和路線','Yamatoji Line'),('鶴見線','Tsurumi Line'),('鶴見線・海芝浦支線','Tsurumi Line'),('伊豆急下田','Izukyū-Shimoda')):
        if ja not in have:add.append((ja,en))
    body=s.rstrip();assert body.endswith('};')
    f.write_text(body[:-2]+''.join('    {"%s","%s"},\n'%r for r in add)+'};\n')
    print(len(add),' '.join(e for _,e in add))
if __name__=='__main__':main()
