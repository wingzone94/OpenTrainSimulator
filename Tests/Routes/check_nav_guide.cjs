const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict')
const html=fs.readFileSync(process.argv[2],'utf8')
assert.doesNotMatch(html,/\b(?:J[A-Z]|T)[ -]?\d\d\b|\b(?:TYO|MKG|YHM|OFN|KWS|SGW|TTK|SMB)\b|<script\s+src=|fetch\(/i)
class Element {
    constructor(){this.style={};this.children=[];this.attributes={};this.textContent=''}
    setAttribute(k,v){this.attributes[k]=v}
    replaceChildren(...nodes){this.children=nodes}
}
const nodes=new Map(Array.from(html.matchAll(/id="([^"]+)"/g),m=>[m[1],new Element()]))
const get=k=>nodes.get(k)
get('dim').hidden=true
get('rate').value=30
const events={}
let callback=null
const doc={getElementById:get,addEventListener:(e,fn)=>events[e]=fn}
const ctx=vm.createContext({document:doc,Option:class {constructor(t,n){this.name=t;this.value=n}},
    requestAnimationFrame:fn=>{callback=fn;return 1},cancelAnimationFrame:()=>{callback=null}})
const js=html.split('<script>')[1].split('</script>')[0]
vm.runInContext(js,ctx,{timeout:2000})
const model=vm.runInContext('({state,tables,move})',ctx)
assert.equal(get('name').textContent,'西大井')
assert.equal(get('stations').children.length,28)
assert.match(get('river').attributes.d,/M/)
get('invert').onclick()
assert.equal(get('name').textContent,'武蔵小杉')
assert.equal(get('scrub').value,29313)
get('invert').onclick()
get('forward').onclick()
assert.equal(get('origin').textContent,'西大井 発')
get('back').onclick()
assert.equal(get('origin').textContent,'武蔵小杉 発')
get('switch').onclick();assert.equal(get('dim').hidden,false)
events.keydown({key:'N',target:{tagName:'BODY'}});assert.equal(get('dim').hidden,true)
get('play').onclick();callback(100);callback(200);assert.ok(get('scrub').value>30460)
doc.hidden=true;events.visibilitychange();assert.equal(callback,null)
for(const down of [false,true]){
    for(const [i,row] of model.tables.calls[+down].entries()){
        const s=model.state(row[1],down)
        assert.equal(s.i,i);assert.equal(s.scale,2.2)
        assert.equal(s.terminal,i===27)
        assert.equal(s.remaining,i===27?0:s.next[1]-s.prev[1])
        if(i>0){
            const near=model.state(row[1]-35,down)
            assert.ok(near.nextPin && near.nextPin[1]<84,JSON.stringify([row,down,near.nextPin]))
        }
    }
}
for(let m=0;m<=60000;m+=100){
    const up=model.state(m,false),dn=model.state(60000-m,true)
    assert.equal(up.ref,dn.ref);assert.equal(up.scale,dn.scale)
    assert.ok(Math.cos(up.angle-dn.angle)<-.99999)
    for(const s of [up,dn]){
        assert.ok(s.scale>=2.2 && s.scale<=8.30001)
        for(const path of Object.values(s.strokes)){
            assert.doesNotMatch(path,/NaN|Infinity/)
            for(const pt of path.matchAll(/[ML](-?[.\d]+) (-?[.\d]+)/g)){
                assert.ok(+pt[1]>=3.99 && +pt[1]<=158.01 && +pt[2]>=3.99 && +pt[2]<=116.01)
            }
        }
    }
}
model.move(60000)
assert.equal(get('remaining').textContent,'到着')
assert.ok(get('forward').disabled)
get('play').onclick();assert.equal(get('scrub').value,0)
if(process.argv[3])fs.writeFileSync(process.argv[3],JSON.stringify([30687,32015,38470,45600].map(m=>model.state(m,false))))
console.log('PASS 28 calls x 2 directions, 1,202 map positions, clipping, markers, reverse, playback, focus and controls')
