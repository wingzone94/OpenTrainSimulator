// The body's doorways must be where the game hangs the leaves. A family copied
// from another one can keep the first one's doorways without any other check
// noticing (E235-0 did, from E235-1000).
const fs=require('fs'),path=require('path'),root=path.resolve(__dirname,'../..');
const dir=process.env.PHOTOFLEET||path.join(root,'Tools/RailArt/PhotoFleet');
const src=JSON.parse(fs.readFileSync(path.join(dir,'order.json'))).concat('studio').map(p=>fs.readFileSync(path.join(dir,p+'.js'),'utf8')).join('\n');
const body=new Function(src+'\nreturn branchDatums')();
const table=JSON.parse(fs.readFileSync(path.join(dir,'branchDatums.js'),'utf8').split('const branchDatums=')[1].split(';')[0]);
const game={};
for(const m of fs.readFileSync(path.join(root,'Source/OTGame/Private/Drive/BranchGeometry.inl'),'utf8').matchAll(/^\s+\{\{(.*)\}\}, \/\/ (\w+)/gm)){
 const cars=m[1].split('}}, {').map(c=>{const n=c.replace(/[f{}]/g,'').split(',').filter(Boolean).map(Number);return{half:n[1],leaf:n[2],doors:n.slice(5,5+n[4])}});
 game[m[2]]=cars;
}
let bad=0;const near=(a,b)=>a.length===b.length&&a.every((v,i)=>Math.abs(v-b[i])<.006);
for(const id in table){
 const b=body[id],g=game[id];if(!g){console.log('FAIL',id,'not in the game table');bad++;continue}
 for(const [k,car] of [['doors',g[0]],['midDoors',g[1]]])
  if(!near(b[k],car.doors)||Math.abs(b.half-car.half)>.006){bad++;console.log('FAIL',id,k,'body',b[k].join(' '),b.half,'game',car.doors.join(' '),car.half)}
}
console.log(bad?'FAIL '+bad:'PASS',Object.keys(table).length,'families');process.exit(bad?1:0);
