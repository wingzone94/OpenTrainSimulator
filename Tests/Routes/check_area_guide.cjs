// Offline guide logic. Exercises menu changes, keyboard and pointer selection
// with minimal SVG nodes. Actual game input and rendering have separate tests.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict')
const html=fs.readFileSync(process.argv[2],'utf8')
assert.equal((html.match(/<svg\b/g)||[]).length,1)
assert.doesNotMatch(html,/\b(?:J[A-Z]|T)[ -]?\d\d\b|\b(?:TYO|MKG|YHM|OFN|KWS|SGW|TTK|SMB)\b|<script\s+src=/i)
class NodeStub {
    constructor(type){this.tag=type;this.children=[];this.attributes={};this.events={}
        this.classList={toggle:(key,truth)=>this[key]=truth}}
    setAttribute(k,v){this.attributes[k]=v}
    appendChild(c){this.children.push(c);return c}
    replaceChildren(){this.children=[]}
    addEventListener(evt,fn){this.events[evt]=fn}
    insertCell(){return this.appendChild(new NodeStub('td'))}
    add(v){this.appendChild(v)}
    focus(){this.hasFocus=true}
    scrollIntoView(){}
}
const nodes=new Map(Array.from(html.matchAll(/id="([^"]+)"/g),m=>[m[1],new NodeStub(m[1])]))
const get=k=>nodes.get(k)
const ctx=vm.createContext({document:{getElementById:get,createElementNS:(ns,k)=>new NodeStub(k),createElement:k=>new NodeStub(k)},Option:class {constructor(t){this.name=t}}})
const source=html.split('<script>')[1].split('</script>')[0]
vm.runInContext(source,ctx,{timeout:1000})
const map=get('map'),menu=get('choice')
const sequence=key=>map.events.keydown({key,preventDefault(){}})
const active=()=>map.children.filter(n=>n.attributes.role==='button')
assert.equal(menu.children.length,23)
assert.equal(get('pick').textContent,'東京')
assert.match(get('delta').textContent,/38\.50 km/)
let total=0
for(let i=0;i<menu.children.length;i++){
    menu.selectedIndex=i;menu.onchange()
    const stops=get('timesheet').children
    const names=stops.map(tr=>tr.children[0].children[0].textContent)
    assert.equal(stops.length,active().length)
    assert.deepEqual(active().map(x=>x.attributes['aria-label'].replace(/を選択$/,'')).sort(),names.slice().sort())
    assert.ok(!names.includes('西船橋'))
    assert.equal(map.children.flatMap(n=>n.children.map(c=>c.textContent)).filter(t=>t==='東西線').length,1)
    assert.ok(map.children.filter(n=>n.attributes.class?.startsWith('off')).every(n=>!n.events.click && !n.attributes.role))
    total+=stops.length
    sequence('Home')
    assert.ok(get('back').disabled)
    assert.equal(get('pick').textContent,names[0])
    sequence('PageDown')
    assert.equal(get('pick').textContent,names[Math.min(9,names.length-1)])
    sequence('End')
    assert.equal(get('pick').textContent,names.at(-1))
    assert.ok(get('ahead').disabled)
    if(i<6){
        assert.equal(names.length,28)
        assert.equal(names.at(-1),i<3?'千葉':'久里浜')
        assert.match(get('delta').textContent,/60\.00 km/)
    }
    const mid=Math.floor(names.length/2)
    const spot=active().find(n=>n.attributes['aria-label']===names[mid]+'を選択')
    spot.events.click()
    assert.equal(get('pick').textContent,names[mid])
    assert.equal(stops.filter(tr=>tr.pick).length,1)
    get('back').onclick()
    assert.equal(get('pick').textContent,names[mid-1])
    get('ahead').onclick()
    assert.equal(get('pick').textContent,names[mid])
}
assert.equal(total,403)
console.log('PASS 23 diagrams, 403 reachable calls and no selectable local-only branches')
console.log('PASS origin/terminal, paging, pointer and keyboard. HTML logic only.')
