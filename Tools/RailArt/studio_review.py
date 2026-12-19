"""Create an offline wipe comparison from matched, guarded Blender shots."""
from pathlib import Path
import argparse
import base64
import hashlib
import json
import struct

SHOTS = ("detail", "daylight", "optical")
SERIES = ("113", "E217", "E235")
KEYS = ("target", "role", "shot", "samples", "seed", "blender", "sensor_mm",
        "lens_mm", "position_m", "aim_m", "shift", "full_size", "crop")


def record(folder, series, shot):
    file = folder / f"{series}_Front_{shot}.png"
    info = json.loads(file.with_suffix(".json").read_text())
    if [info[k] for k in ("target", "role", "shot")] != [series, "Front", shot]:
        raise ValueError(f"Wrong shot in {file}")
    data = file.read_bytes()
    if hashlib.sha256(data).hexdigest() != info["png_sha256"]:
        raise ValueError(f"Image changed after rendering {file}")
    a, b, c, d = info["crop"]
    if struct.unpack(">II", data[16:24]) != (c-a, d-b):
        raise ValueError(f"Unexpected dimensions in {file}")
    return info, "data:image/png;base64," + base64.b64encode(data).decode()


def compare(before, after, series, shot, materials=False):
    a, src_a = record(before, series, shot)
    b, src_b = record(after, series, 'optical' if materials else shot)
    errors = [name for name in KEYS if a[name] != b[name] and not (materials and name == 'shot')]
    stable = {"Tools/RailArt/studio.py", "Tools/RailArt/reference_views.py"}
    if materials:
        # Material inspection compares two shader setups on the same stock.
        # Everything except the renderer, its glass module and probe must match.
        if shot != 'detail' or b['optics']['corner_attribute'] != 'AO':
            raise ValueError("Material comparison requires detail followed by optical")
        stable = set(a['input_sha256']) | set(b['input_sha256'])
        stable.update({'Art/' + series + '.blend', 'Art/Cabs.blend', 'Art/RightOfWay.blend',
                       'Tools/RailArt/reference_views.py', 'Tools/RailArt/stock.json'})
        stable.difference_update({"Tools/RailArt/studio.py", "Tools/RailArt/studio_optical.py",
                                  "Art/Textures/Fleet_Refl.png"})
    elif shot == 'optical':
        stable.update(["Tools/RailArt/studio_optical.py", "Art/Textures/Fleet_Refl.png"])
        if a["optics"] != b["optics"]:
            errors.append("optics")
    for key in stable:
        if key not in a['input_sha256'] or a['input_sha256'][key] != b['input_sha256'].get(key):
            errors.append(key)
    if errors:
        raise ValueError("Unmatched shot settings " + ", ".join(errors))
    left, top, right, bottom = a["crop"]
    return dict(name=series, before=src_a, after=src_b, width=right-left, height=bottom-top,
                left=left, top=top, full=a["full_size"], spp=a["samples"], lens=a["lens_mm"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--shot", choices=SHOTS, default="detail")
    parser.add_argument("--series", choices=SERIES, nargs="+", default=SERIES)
    parser.add_argument("--materials", action="store_true",
                        help="compare detail with optical on matching vehicle assets")
    args = parser.parse_args()
    if args.materials and args.shot != 'detail':
        parser.error("--materials requires a detail baseline")
    pairs = [compare(args.before, args.after, s, args.shot, args.materials) for s in args.series]
    mode = "materials" if args.materials else args.shot
    out = args.after / f"compare-{mode}.html"
    labels = MATERIALS if args.materials else SHAPES
    page = PAGE
    for token, text in labels.items():
        page = page.replace(token, text if isinstance(text, str) else json.dumps(text, ensure_ascii=False))
    with out.open("x", encoding="utf-8") as f:
        f.write(page.replace("SHOTS_JSON", json.dumps(pairs)))
    print(out)


SHAPES = dict(
    VIEW_TITLE="先頭部の形状比較", LEFT_LABEL="調整前", RIGHT_LABEL="調整後",
    CONDITIONS="撮影条件を揃え、Blenderの車両原本を比較しています。",
    TIP_JSON={
        "113":"左右の窓の下端、ワイパーの傾き、貫通扉の窓枠に注目してください。",
        "E217":"左右の前面窓の上端を、中央の3灯から屋根の肩まで追ってください。",
        "E235":"ガラス下端と青い額縁、連結器の両側にあるスカートの折れを見比べてください。"})
MATERIALS = dict(
    VIEW_TITLE="前面ガラスと車体の陰影", LEFT_LABEL="形状点検", RIGHT_LABEL="材質点検",
    CONDITIONS="同じ先頭車とカメラで、ガラス・頂点色・車内灯の設定を切り替えています。",
    TIP_JSON={
        "113":"貫通扉の窓と運転窓を比較してください。後続車の扉の配置も変更されているため、先頭部に絞ってご覧ください。",
        "E217":"運転窓の奥の遮光幕、斜めから見た側面窓、スカートの裾の汚れを比較してください。",
        "E235":"大窓の中の座席と仕切り板に注目してください。上端の斜めの白い線は客室灯が見えていると考えられます。"})


PAGE = r"""<!doctype html>
<html lang="ja"><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>VIEW_TITLE ・ OpenTrain Simulator</title>
<style>
*{box-sizing:border-box}body{background:#10202b;color:#eef6fc;font:15px/1.6 system-ui,sans-serif;margin:0}
main{max-width:1200px;margin:auto;padding:clamp(12px,3vw,36px)}h1{font-weight:620;letter-spacing:.02em;font-size:clamp(23px,3.8vw,38px);line-height:1.25;margin:4px 0 20px}
small{color:#76dec6;letter-spacing:.13em}p{margin:12px 0;color:#bfd1df}nav,footer{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
button{font:inherit;cursor:pointer;color:inherit;border:1px solid #547181;border-radius:6px;background:#172f3e;padding:5px 14px}
button[aria-pressed=true]{background:#80e3ca;color:#092931;border-color:#80e3ca}
#frame{width:100%;position:relative;overflow:hidden;touch-action:pan-y;cursor:ew-resize;background:#384955;margin:0 auto}
img{width:100%;display:block;user-select:none;pointer-events:none}#a{position:absolute;inset:0;clip-path:inset(0 calc(100% - var(--x)) 0 0)}
#edge{position:absolute;inset-block:0;left:var(--x);width:2px;background:#9bffe2;box-shadow:0 0 3px #122}
#edge:after{content:'↔';position:absolute;left:-14px;top:50%;width:30px;background:#9bffe2;color:#082931;text-align:center;line-height:30px;border-radius:20px}
input{flex:1;min-width:125px;accent-color:#7fe0c8}#info,#position{font-variant-numeric:tabular-nums;font-size:13px}
#frame.bright img{filter:brightness(300%)}#position{display:block;color:#a0c7da}
article{display:grid;grid-template-columns:minmax(250px,2fr) minmax(240px,1fr);gap:30px;margin:22px 0}
aside{border-top:1px solid #466070;padding-top:16px}#note{font-size:18px;color:white}footer{margin-top:12px}
@media(max-width:750px){article{grid-template-columns:auto;gap:14px}}
</style>
<main><small>OPEN TRAIN SIMULATOR　/　BLENDER 4.5.17</small><h1>VIEW_TITLE</h1>
<nav id="tabs" aria-label="車両を選択"></nav>
<article><div>
<div id="frame" style="--x:50%"><img id="b" alt="RIGHT_LABEL"><img id="a" alt="LEFT_LABEL"><span id="edge"></span></div>
<footer><button id="old">LEFT_LABEL</button><input id="slider" type="range" min="0" max="100" value="50" aria-label="LEFT_LABELの表示割合"><button id="new">RIGHT_LABEL</button><button id="half">中央</button></footer>
</div><aside><small>注目するところ</small><p id="note"></p>
<p>画像の境界を左右に動かすと、左にLEFT_LABEL、右にRIGHT_LABELが表示されます。矢印キーでも操作できます。</p>
<p>CONDITIONS実車写真やゲーム内の映像は含みません。</p>
<p id="info"></p>
<button id="shadow" aria-pressed="false">暗部を明るく表示</button>
<p>暗部の確認中は両画像の明るさを表示上のみ3倍にします。元の色や明暗差は通常表示で確認してください。</p>
<span id="position"></span></aside></article></main>
<script>
const data=SHOTS_JSON;
const names={"113":"113系","E217":"E217系","E235":"E235系1000番台"};
const tips=TIP_JSON;
const el=id=>document.getElementById(id);
const stage=el('frame'), slider=el('slider');
let active;
function split(value){slider.value=Math.min(100,Math.max(0,value));stage.style.setProperty('--x',slider.value+'%');el('edge').hidden=[0,100].includes(+slider.value)}
function show(i){
 const item=data[i];active=item;
 el('position').textContent='ポインターで撮影時の画像上の座標を確認できます。';
 el('a').src=item.before;el('b').src=item.after;
 el('note').textContent=tips[item.name];
 el('info').textContent=item.width+' × '+item.height+' px　／　'+item.spp+'サンプル　／　'+item.lens.toFixed(1)+' mm';
 Array.from(el('tabs').children).forEach((btn,idx)=>btn.setAttribute('aria-pressed',idx===i));
 split(50);
}
data.forEach((d,i)=>{const btn=document.createElement('button');btn.textContent=names[d.name];btn.onclick=()=>show(i);el('tabs').append(btn)});
slider.oninput=()=>split(+slider.value);
el('old').onclick=()=>split(100);el('new').onclick=()=>split(0);el('half').onclick=()=>split(50);
el('shadow').onclick=()=>{
 const on=stage.classList.toggle('bright');
 el('shadow').setAttribute('aria-pressed',on);
 el('shadow').textContent=on?'通常表示に戻す':'暗部を明るく表示';
};
function move(ev){
 const box=stage.getBoundingClientRect();
 const u=Math.max(0,Math.min(1,(ev.clientX-box.left)/box.width));
 const v=Math.max(0,Math.min(1,(ev.clientY-box.top)/box.height));
 const x=active.left+Math.min(active.width-1,Math.floor(u*active.width));
 const y=active.top+Math.min(active.height-1,Math.floor(v*active.height));
 el('position').textContent='元画像 '+active.full.join(' × ')+' px　／　x '+x+'　y '+y;
 if(stage.hasPointerCapture(ev.pointerId))split(100*u);
}
stage.onpointerdown=e=>{stage.setPointerCapture(e.pointerId);move(e)};
stage.onpointermove=move;
show(0);
</script></html>"""

if __name__ == "__main__":
    main()
