const assert=require('assert/strict'),fs=require('fs'),vm=require('vm')
const path=process.argv[2],source=fs.readFileSync(path,'utf8')
const cards=Array.from(source.matchAll(/<article id="([A-Z0-9]+)" data-line="([A-Z]+)" data-key="([^"]+)" data-transfer="([01])">/g),m=>({id:m[1],dataset:{line:m[2],key:m[3],transfer:m[4]}}))
const buttons=['','JO','JK','JB','TRANSFER'].map(line=>({dataset:{line},setAttribute:(key,val)=>{}}))
const controls={q:{value:''},result:{},none:{}}
const ctx={document:{getElementById:id=>controls[id],querySelectorAll:sel=>sel=='article'?cards:buttons}}
vm.runInNewContext(source.split('<script>')[1].split('</script>')[0],ctx)
const visible=()=>cards.filter(c=>!c.hidden).map(c=>c.id)
const query=s=>{controls.q.value=s;controls.q.oninput()}
if(process.argv[3])assert.equal(visible().length,+process.argv[3])
assert.equal(cards.length,new Set(visible()).size)
assert(cards.length>=56)
for(const card of source.match(/<article [^]*?<\/article>/g)){
 assert(card.includes('https://commons.wikimedia.org/wiki/File:'))
 assert(card.includes('data:image/'))
 assert(card.includes('rel="license"')!==card.includes('パブリックドメイン'))
}
assert.equal(cards.length,[...source.matchAll(/パブリックドメイン（原典参照）/g)].length+[...source.matchAll(/rel="license" href="https:\/\/creativecommons\.org\/licenses\/by-sa\/4.0\/"/g)].length)
query('ＪＯ ０６');assert.deepEqual(visible(),['JO06'])
query('逗子');assert.deepEqual(visible().filter(id=>id.startsWith('JO')),['JO05','JO06'])
query('00000');assert(!controls.none.hidden)
query('');assert(controls.none.hidden)
for(const b of buttons){
 b.onclick()
 if(b.dataset.line==='TRANSFER')assert.deepEqual(visible(),cards.filter(c=>c.dataset.transfer==='1').map(c=>c.id))
 else if(b.dataset.line)assert(visible().every(id=>id.startsWith(b.dataset.line)))
 assert.equal(!!b.hidden,!visible().length)
}
if(cards.length>=37){
 buttons[0].onclick();query('保土ヶ谷');assert.deepEqual(visible().filter(id=>id.startsWith('JO')),['JO12'])
 query('ＪＯ－３７');assert.deepEqual(visible(),['JO37'])
}
if(cards.length>=56){
 buttons[2].onclick();query('鶴見');assert.deepEqual(visible(),['JK15'])
 buttons[3].onclick();query('亀戸');assert.deepEqual(visible(),['JB23'])
}
console.log('OK',path,cards.length,'credits')
