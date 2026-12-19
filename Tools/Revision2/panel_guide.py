"""Export the local typeset station panels for offline visual QA."""
from pathlib import Path
import csv,shutil,hashlib,argparse,html

root=Path(__file__).resolve().parents[2]
table=root/'Tools/RailArt/jo_panels.csv'
def write(src,target):
    images=target/'画像'
    images.mkdir(parents=True,exist_ok=True)
    with table.open(encoding='utf8') as f:rows=list(csv.DictReader(f))
    assert len(rows)==28
    items=[]
    hs=[]
    for n,r in enumerate(rows):
        initials=r['hub']
        number=r['code']
        if r['js']=='1':number+=' · JS'+r['code'][2:]
        if initials:number+='　'+initials
        if r['zone']:number+='　'+' '.join(r['zone'])
        for f in ('fwd','rev'):
            path=src/(r['code']+'_'+f+'.png')
            assert path.is_file()
            hs.append((path.name,hashlib.sha256(path.read_bytes()).hexdigest()))
            shutil.copy2(path,images/path.name)
        source='yokosuka' if n<19 else 'sobu'
        items.append(f'''<article data-search="{html.escape(' '.join(r.values()))}" data-hub="{initials}">
<header><h2>{r['ja']}</h2><span>{number}</span></header>
<div><img alt="{r['ja']}駅の比較用駅名標" src="画像/{r['code']}_fwd.png" width="992" height="240"></div>
<footer><span>{r['kana']}　{r['en']}</span><a href="https://ekimeihyo.net/e/jre/{source}.php">写真の掲載元 ↗</a></footer>
</article>''')
    with (target/'画像指紋.csv').open('w',encoding='utf-8-sig',newline='') as f:
        out=csv.writer(f);out.writerow(['ファイル名','SHA256']);out.writerows(hs)
    (target/'駅名標台帳.csv').write_text(table.read_text(),encoding='utf-8-sig')
    (target/'駅名標.html').write_text(PAGE.replace('@PANELS@','\n'.join(items)),encoding='utf8')
PAGE=r"""<!doctype html>
<html lang="ja"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>久里浜から千葉へ　駅名標原稿</title>
<style>
:root{font-family:-apple-system,"Hiragino Sans",sans-serif;color:#172837;background:#eef3f6}
body{margin:0 auto;max-width:1620px}main{padding:26px clamp(16px,4vw,64px)}
h1{font-size:clamp(27px,3vw,48px);letter-spacing:-.04em;margin:8px 0 14px}
h2{margin:0;font-size:20px}p{font-size:14px;line-height:1.8;margin:5px 0;color:#405469}
small{font-weight:700;letter-spacing:.14em;color:#176a58}
nav{display:flex;gap:8px;flex-wrap:wrap;align-items:center;position:sticky;top:0;padding:16px 0;background:#eef3f6f5;margin:12px 0 4px}
input,button{font:inherit;color:#1e3447;border:1px solid #b5c4d1;border-radius:8px;background:white;padding:.57em .9em}
button{cursor:pointer}button[aria-pressed=true]{background:#103b61;color:white}output{margin-left:auto;font-size:14px;color:#33556f}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(490px,100%),1fr));gap:18px}
article{background:white;border:1px solid #dde5e9;border-radius:13px;overflow:hidden}
header,footer{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:14px 20px}
header span{font-size:15px;font-weight:700;letter-spacing:.042em;color:#103e76}
article div{background:#19222c;padding:10px 7px 6px}img{display:block;max-width:100%;height:auto;width:100%}
footer{font-size:13px;color:#526678}a{color:#0c5d91}
@media(max-width:570px){nav{position:static;font-size:13px}input{width:100%}header,footer{padding:12px}footer{font-size:11px}}
@media print{nav{display:none}article{break-inside:avoid}}
</style>
<main><small>OPENTRAIN SIMULATOR　/　横須賀線・総武快速線</small>
<h1>久里浜から千葉へ　駅名標原稿</h1>
<p>28駅の両面を駅番号順に掲載しました。方向を切り替えると片矢印の向きと隣駅の番号が変わります。両矢印と起点の案内は両面で共通です。</p>
<p>比較用に独自に組版したゲーム内原稿です。文字の形、取付位置と寸法には推定が含まれます。駅ごとの写真は参照先で確認できます。個人利用限定。</p>
<nav><input type="search" placeholder="駅名・読みによる検索、MKGなど" aria-label="駅名またはコードで検索">
<button id="fwd" aria-pressed="true">千葉方面</button><button id="rev" aria-pressed="false">久里浜方面</button>
<button id="hub" aria-pressed="false">3レターコードのある駅</button><output aria-live="polite">28駅</output></nav>
<section>@PANELS@</section>
<p><a href="駅名標台帳.csv">駅名標台帳</a>　<a href="https://www.jreast.co.jp/press/2016/tokyo/20160804_t01.pdf">JR東日本の駅ナンバリング資料</a>　写真の参照先は「駅名標あつめ。」です。写真データは含みません。</p>
</main>
<script>
const search=document.querySelector('input'),buttons=[...document.querySelectorAll('button')],rows=[...document.querySelectorAll('article')]
function update(){
 const q=search.value.trim().toLowerCase(),only=buttons[2].getAttribute('aria-pressed')==='true'
 const suffix=buttons[1].getAttribute('aria-pressed')==='true'?'_rev.png':'_fwd.png'
 let n=0
 for(const row of rows) {
  row.hidden=!!(only&&!row.dataset.hub)||!row.dataset.search.toLowerCase().includes(q)
  if(row.hidden) continue
  n++
  const im=row.querySelector('img'),next=im.src.replace(/_(rev|fwd)\.png$/,suffix)
  if(im.src!==next)im.src=next
 }
 document.querySelector('output').textContent=n?n+'駅':'該当駅がありません'
}
buttons.forEach((b,i)=>b.onclick=()=>{
 if(i===2)b.setAttribute('aria-pressed',b.getAttribute('aria-pressed')!=='true')
 else for(let j=0;j<2;j++)buttons[j].setAttribute('aria-pressed',i===j)
 update()
})
search.oninput=update
</script></html>"""
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('src',type=Path)
    p.add_argument('dest',type=Path)
    a=p.parse_args()
    write(a.src,a.dest)
