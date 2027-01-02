// Values of the 115/113 family that go with jnr115.js.
{
 const green=paintB3('2d4c34'),orange=paintB3('d86f25');
 for(const id of ['S115','T113']){
  const s=localShapes[id];
  Object.assign(s,{paint:'d86f25',doorTint:orange,tone:orange,skirtTint:undefined,
   faceRows:[[0,green],[1.780,orange],[3.190,green]],zones:[[0,1.780,green],[3.190,9,green]]});
 }
 // The Yokosuka colours use the same masks (Commons, JR_East_115-Suka-color.jpg). The
 // blinds are blue with white letters.
 for(const id of ['Y113','Y115']){const s=localShapes[id],blue=paintB3('1d4268'),cream=paintB3('e3cfa6');Object.assign(s,{faceRows:[[0,blue],[1.780,cream],[3.190,blue]],zones:[[0,1.780,blue],[3.190,9,blue]],paint:'e3cfa6',tone:cream,doorTint:cream,skirtTint:undefined,blind:['1b3350','frost'],apron:true});if(s.number)s.number='M7'}
 for(const id of ['S115','T113','Y113','Y115','N115','K115','U115','U113','W113'])Object.assign(localShapes[id],{flushGlass:true,
  frontWindows:[[-1.343,-.520,2.415,3.060],[-.330,.330,2.415,3.050],[.520,1.343,2.415,3.060]],
  profile:{...localShapes[id].profile,knots:[1.007,9.720,1.043,9.738,1.092,9.746,1.641,9.752,2.028,9.753,2.303,9.753,2.927,9.738,3.110,9.728,3.215,9.712,3.310,9.684,3.400,9.640,3.480,9.582,3.550,9.512,3.610,9.434,3.645,9.370,3.663,9.315]}});
 // Shinano Railway S10 (Commons, Shinano_railway_115_S10.jpg): four stripes in the foot,
 // grey from 1.58 to 2.29 m, black face on the gangway frame, crossing plate folded up.
 const red=paintB3('a81d33'),white=paintB3('ece6df'),grey=paintB3('505257'),K=localShapes.K115;
 const stripes=[[1.061,1.100],[1.135,1.169],[1.197,1.237],[1.288,1.333]];
 Object.assign(K,{number:'S10',faceRows:[[0,red],...stripes.flatMap(([b,t])=>[[b,white],[t,red]]),[1.578,grey],[2.288,red]],
  paint:'505257',tone:grey,doorTint:paintB3('45484d'),skirtTint:paintB3('a01a2f'),rimRubber:true,apron:true,
  zones:[...stripes.map(([b,t])=>[b,t,paintB3('ddd3c2')]),...K.zones.filter(z=>z[3]).map(z=>[z[0],z[1],red,z[3]])]});
 // Nagano colours (Commons, JR_East_115_Nagano-color_at_Kobuchizawa_Station.jpg): the
 // white brow starts above the glass and the green line is 16 cm deep.
 {
  const white=paintB3('e2e2da'),green=paintB3('5cb3a0'),blue=paintB3('7ba4c9');
  Object.assign(localShapes.N115,{paint:'7ba4c9',tone:blue,faceRows:[[0,white],[1.820,green],[1.985,blue],[3.200,white]],
   zones:[[0,1.820,white],[1.820,1.985,green],[3.235,9,white]],doorTint:paintB3('d9dbd8'),skirtTint:paintB3('47494c'),blind:['4a6076','frost'],rimRubber:true});
 }
 // Okayama yellow (Commons, JR_West_115_Series_Okayama_D22_at_Seto_Station.jpg and
 // JRW_Series113-2000_B19.jpg): one colour all over, no bellows, dark skirt on D-22.
 for(const [id,paint,skirt,blind] of [['U115','e0a22e','3a3836',['15171a','led']],['U113','e8a92f','77797a',['22262a','frost']]]){
  const y=paintB3(paint);
  Object.assign(localShapes[id],{paint,tone:y,doorTint:y,faceRows:[[0,y]],skirtTint:paintB3(skirt),blind,number:'',noBellows:true,apron:true});
 }
 // JR West renewal colours (Commons, JNR_113_series_EMU_023_W.JPG, set L3 at 301 px/m).
 {
  const beige=paintB3('c8bda6'),blue=paintB3('3560cf'),brown=paintB3('6e5a50');
  Object.assign(localShapes.W113,{paint:'c8bda6',tone:beige,doorTint:beige,faceRows:[[0,beige],[1.775,blue],[1.910,brown],[3.235,beige]],
   skirtTint:paintB3('a9afb7'),blind:['1f7186','frost'],noBellows:true,apron:true,doorBands:true,domeHorn:true});
 }
}
