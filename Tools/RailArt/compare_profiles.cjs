// Compare two trusted project checkouts, without loading either editor.
// The front shell is sampled, not the projecting lamps, gangway or coupler.
'use strict';
const fs=require('node:fs'),path=require('node:path');
const assert=require('node:assert/strict');
function loadFamily(dir){
 const js=JSON.parse(fs.readFileSync(path.join(dir,'order.json'),'utf8'))
   .map(f=>fs.readFileSync(path.join(dir,f+'.js'),'utf8')).join('\n');
 return new Function(js+'\nreturn {localShapes,faceMap};')();
}
const [baseline,out]=process.argv.slice(2);
if(!baseline||!out)throw Error('Usage: node compare_profiles.cjs <old PhotoFleet> <new csv file>');
const prev=loadFamily(path.resolve(baseline)),curr=loadFamily(path.join(__dirname,'PhotoFleet'));
function row(record,u){
 const {family,s}=record;
 const F=family.faceMap(s);
 const x=z=>F(u,z)[0];
 const mm=(x(2.15)-x(3.15))*1000;
 assert(Number.isFinite(mm));
 return [mm.toFixed(1),(Math.atan2(mm,1000)*180/Math.PI).toFixed(2),...s.doors.map(String),
  ...(s.doors.length===3?['']:[]),String(s.crew)];
}
const metric=['モデル後退量mm','モデル傾斜度','最後部扉m','扉2m','扉3m','扉4m','乗務員扉m'];
const lines=[['形式','識別子','車体中心からの横位置m','下端高さm','上端高さm',
 ...metric.map(x=>'Beta4 '+x),...metric.map(x=>'UnoLink '+x),'実車の寸法照合']];
for(const id of ['U113','U115','U227','G313','G315','G211','Y205','N233','Y233','U223','A131']){
 const s=curr.localShapes[id],old=prev.localShapes[id];
 for(const u of [0,.82,-.82]){
  const first=row({family:prev,s:old},u),second=row({family:curr,s},u);
  assert(+first[0]>+second[0] && +second[0]>=0,id);
  lines.push([s.name,id,u,2.15,3.15,...first,...second,'未確認']);
  if(u===0)console.log(id,first[0],second[0],'mm',first[1],second[1],'deg');
 }
}
assert(lines.every(r=>r.length===lines[0].length));
fs.writeFileSync(out,'\ufeff'+lines.map(r=>r.join(',')).join('\r\n')+'\r\n',{flag:'wx'});
