// Original small dot-matrix lettering. No line icons, line numbers or station codes.
// Arrows and numbers on the stock are vehicle details only.
const glyphs={
 '0':'0e11131519110e','1':'040c040404040e','2':'0e11010204081f','3':'1f02060101110e',
 '4':'02060a121f0202','5':'1f101e0101110e','6':'0608101e11110e','7':'1f010204080808',
 '8':'0e11110e11110e','9':'0e11110f01020c','-':'0000001f000000','.':'00000000000c0c',' ':'00000000000000','/':'01020204080810',
 A:'0e11111f111111',B:'1e11111e11111e',C:'0f10101010100f',D:'1e11111111111e',E:'1f10101e10101f',
 F:'1f10101e101010',G:'0f10101311110f',H:'1111111f111111',I:'0e04040404040e',J:'0702020212120c',
 K:'11121418141211',L:'1010101010101f',M:'111b1515111111',N:'11111915131111',O:'0e11111111110e',
 P:'1e11111e101010',Q:'0e11111115120d',R:'1e11111e141211',S:'0f10100e01011e',T:'1f040404040404',
 U:'1111111111110e',V:'11111111110a04',W:'11111115151b11',X:'11110a040a1111',Y:'11110a04040404',Z:'1f01020408101f'
};
const kanji={
 各:'080 1fc 204 148 030 0cc 703 1fc 104 104 1fc',
 停:'110 2ff 444 47c 144 1ff 181 17c 110 110 130',
 快:'210 27e 254 654 65f 210 218 228 244 282 301',
 速:'010 4ff 010 47e 052 07e 610 239 254 290 4ff',
 普:'104 7ff 050 252 154 7ff 000 1fc 104 1fc 1fc',
 通:'0fe 404 028 0fe 692 0fe 292 2fe 292 291 4ff',
 福:'2fe 400 77c 144 27c 700 6fe 392 2fe 292 2fe',
 井:'108 108 7ff 108 108 108 7ff 108 208 208 408',
 大:'020 020 020 7ff 020 050 050 088 104 202 401',
 聖:'7e0 25f 3d1 251 3df 7c0 020 3fe 020 1fc 7ff',
 寺:'020 3fe 020 7ff 008 7ff 008 108 088 008 018',
 海:'440 0ff 280 07e 04a 0ff 252 27e 448 4ff 00c',
 老:'042 3fa 044 048 7ff 0a0 144 27c 440 041 03f',
 名:'080 0fc 104 208 090 060 1fc 704 104 104 1fc',
 横:'224 2ff 724 2ff 310 6fe 692 2fe 292 2fe 241',
 浜:'40c 078 240 07e 048 048 2ff 200 424 442 481',
 新:'210 7d7 284 7c7 114 7d4 114 555 316 511 111',
 羽:'7df 041 451 249 041 0c3 145 249 411 041 0c3',
 沢:'400 07e 242 042 07e 050 250 248 444 482 501',
 敦:'210 7d0 418 7a7 4be 785 105 78a 109 514 163',
 賀:'100 79f 291 491 0df 3fc 204 3fc 204 3fc 606'
};
// Close up, signs use the 24-dot characters. Runs of lit dots are one quad.
function fineLettering(m,F,glyph,u,z,w,h,d,mat,rev){
 const set=glyph.map(c=>c===' '?{n:9,rows:[]}:(v=>({n:+v[0],rows:v.slice(1)}))(signGlyphs[c].split(' ')));
 const total=set.reduce((k,g)=>k+g.n+2,-2),sy=h/21,sx=Math.min(w/total,sy*1.12);
 let pos=u-sx*total/2;
 for(const {n,rows} of set){
  rows.forEach((row,j)=>{
   const bits=parseInt(row,16),t=z+sy*(12-j),b=t-sy;
   for(let i=0;i<n;i++){
    if(!(bits&(1<<(n-1-i))))continue;
    const start=i;
    while(i<n-1&&bits&(1<<(n-2-i)))i++;
    const l=pos+sx*start,r=pos+sx*(i+1);
    m.quad(mat,F(l,b,d),F(r,b,d),F(r,t,d),F(l,t,d),rev);
   }
  });
  pos+=(n+2)*sx;
 }
}
function lettering(m,F,str,u,z,w,h,d,mat='matrix',rev=false,dots=false){
 if(!m.mid)return;
 const local=c=>!kanji[c] && typeof branchKanji!=='undefined' && branchKanji[c];
 const glyph=[...str];
 if(m.near&&glyph.every(c=>c===' '||signGlyphs[c]))return fineLettering(m,F,glyph,u,z,w,h,d,mat,rev);
 const total=glyph.reduce((k,c)=>k+(kanji[c]?12:local(c)?17:6),-1);
 let pos=u-w/2;
 for(const c of glyph){
  const ja=kanji[c]||local(c),rows=ja?ja.split(' '):glyphs[c].match(/../g),n=ja?rows.length:5;
  const sx=w/total,sy=h/rows.length;
  for(let j=0;j<rows.length;j++){
   let bits=parseInt(rows[j],16);
   const base=z+h/2-(j+1)*sy;
   for(let i=0;i<n;i++){
    if(!(bits&(1<<(n-1-i))))continue;
    const start=i;
    if(!dots)while(i<n-1 && bits&(1<<(n-2-i)))i++;
    const pad=dots?.085:0;
    const a=pos+sx*(start+pad),b=pos+sx*(i+1-pad),y=base+pad*sy,t=base+(1-pad)*sy;
    m.quad(mat,F(a,y,d),F(b,y,d),F(b,t,d),F(a,t,d),rev);
   }
  }
  pos+=(n+1)*sx;
 }
}
function display(m,F,u,z,w,h,main,roman,kind='各停',d=.031,color='snow',space=.29){
 m.patch('seal',F,u-w/2-.024,u+w/2+.024,z-h/2-.021,z+h/2+.021,d,.033,8,2);
 m.patch('screen',F,u-w/2,u+w/2,z-h/2,z+h/2,d+.002,.022,8,2);
 if(!m.mid)return;
 const l=u-w/2,k=kind?w*space:0;
 if(kind){
  m.patch(kind==='特急'?'sorange':kind==='快速'?'tky':'indigo',F,l+.013,l+k-.01,z-h*.386,z+h*.395,d+.006,.014,3,2);
  lettering(m,F,kind,l+k/2,z,k*.78,h*.575,d+.01,'snow',false,m.near);
 }
 lettering(m,F,main,u+k/2,z+(m.near&&roman?.105*h:0),Math.min((w-k)*.81,main.length*h*.81),h*.603,d+.008,color,false,m.near);
 if(m.near&&roman)lettering(m,F,roman,u+k*.5,z-.337*h,Math.min((w-k)*.83,roman.length*.148*h),.155*h,d+.008,'matrix');
}
