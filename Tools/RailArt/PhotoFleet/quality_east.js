// Visual estimates only. See docs/QUALITY_EAST.md for the observed cars.
// Keep the inherited shape and pantograph records independent of this pass.
function qualityEast(s){
 const glass={
  W113:'26323a',H233:'1e3940',S235:'1b3834',P2092:'1c3037',
  A131:'1b303a',N131:'162e3a',B131:'152b39',M131:'172c3a',B127:'222e32',E127:'263531',
  Y217:'202f3c',B101:'343e42',B103:'303633',T113:'2b3736',Y113:'25313b',U113:'282e31',
  S115:'2b3432',N115:'263441',K115:'273235',U115:'2c3234',C201:'18262d',M205:'253337',
  Y205:'17242b',B205:'1d2b34',J205:'233036',T211:'232e33',N211:'24333b',G211:'263034',
  S231:'192d39',S2319:'233039',J231:'1a2f39',M231:'25372f',T231:'172a38',K231:'192831',
  C233:'162832',N233:'192d38',J233:'1e323b',K233:'142832',Y233:'1b2c39',S233:'182c37',
  M235:'162b32',Y235:'162735',P209:'1c2e38',P2099:'192733',S2095:'242e34',K2095:'1a3039',
  E215:'27323e',C311:'203338',G313:'233638',C313:'293638',G315:'1e303c',W207:'28343e',
  W221:'19303a',W223:'243441',U223:'202f33',W225:'2f3539',U227:'233036',W321:'232d38',KSR1:'202d36'
 };
 if(glass[s.id])s.glassTint=glass[s.id];
 // Window belts, leaf finishes and cooler footprint estimated from side views.
 if(s.id==='W113'){
  s.zones=[[1.775,1.910,paintB3('3560cf')],[1.910,3.120,paintB3('6e5a50')]];
 }
 if(s.id==='H233'){
  s.scheme=[[1.47,1.695,'1e98b6'],[1.695,1.815,'e4c22c'],[3.085,3.155,'e4c22c'],[3.155,3.235,'1e98b6']]
   .map(([a,b,c])=>[a,b,paintB3(c)]);
  s.eastWidth=[.73,.72,2.05];
 }
 if(s.id==='S235'){
  s.doorHead=[.625,3.355];
  // B31 at Tsudanuma, July 2026: a golden yellow, not lemon.
  s.leafTint=paintB3('e2a516');
  s.hoopTone=paintB3('e2a516');
  s.eastWidth=[.74,.72,2.06];
 }
 if(s.id==='P2092'){
  s.mullions=[.64];
  s.sash=[1.955,2.945];
  s.ac=[[0,3.35]];
 }
 // Cushion and optional contrasting back. Leave unobserved interiors alone.
 const cloth={
  B101:['9c4538'],B103:['263e75'],U115:['a9543c'],G211:['832e44'],T211:['236076'],
  C201:['609b9e'],M205:['286144'],J205:['215dae'],B205:['266347'],P2092:['24509a'],
  E127:['31734d'],A131:['254993','b58a4b'],N131:['243e6d'],M131:['214b89'],B131:['214985','b9904d'],
  Y217:['314f88','263e69'],J231:['273e78'],M231:['216866'],K231:['295498'],
  C233:['804431','bc714a'],N233:['2d538c'],KE5:['93465c'],Y233:['275b42'],S233:['1e5858'],J233:['213769'],K233:['295493'],
  M235:['696b6c','75a946'],Y235:['265596'],C311:['374e68'],C313:['245a9c'],
  W221:['765446'],U223:['425d79'],W223:['2d5544'],W225:['523740'],U227:['513831'],
  W321:['596943'],KSR1:['262529','a03a39'],W113:['775749','977462']
 }[s.id];
 if(cloth)s.seatTints=cloth.map(c=>toTint(c,'ivory'));
 // Skirt profiles in metres. No changes to coupling point or running envelope.
 const guards={
  B205:{bar:.525,post:1.30,tone:'d4d9dc'},
  J205:{bar:.525,post:1.30,tone:'d7dada'},
  W321:{tone:'868686',bar:.545,post:.660,slant:0,low:1.080,knee:.50,lipTone:'a6a5a2',lipZ:[.262,.455]},
  W225:{bar:.432,post:.545,tone:'a3a4a4'},
  W207:{tone:'999da3',gap:.27,bar:.62,post:.675,slant:0,low:1.150,knee:.46},
  W223:{bar:.520},
  W221:{tone:'707275',gap:.28,bar:.64,post:.720,low:1.130,knee:.48},
  C311:{gap:.25,bar:.540,tie:.355,lipTone:'63676c',post:.66,slant:.02,tone:'8a929c'},
  G211:{gap:.27,b:.320,bar:.540,post:.80,tone:'8894a0'},
  T211:{gap:.27,b:.320,bar:.540,post:1.08,tone:'9fa8af'},
  N211:{gap:.47,b:.225,bar:.550,tie:.400,post:1.07,slant:0,bottomLip:.045,tone:'74726f'}
 };
 if(guards[s.id])s.guard={...s.guard,...guards[s.id]};
 // No inspection hatch in the skirts of these on the photographs.
 if(['G211','T211','N211','C311','E127','B127','C85'].includes(s.id))s.hiDetail={...s.hiDetail,skirt:{hatches:false}};
 if(s.id==='U227'||s.id==='KSR1'||s.id==='E215'){
  s.hiDetail={...s.hiDetail,glass:{sunVisor:false}};
 }
 if(s.id==='E215')s.skirt={...s.skirt,hole:.458,cut:.467};
}
