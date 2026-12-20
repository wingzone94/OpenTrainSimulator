// Originals for the five extension corridors. Sizes, sight lines, panel
// heights and equipment are visual estimates. See docs/Beta3RollingStock.md.
// The same vertices are used for the accessible cab and the passing trains.
const paintB3=hex=>hexRGB(hex).map((x,i)=>clamp((x/materials.white[i])**2.2));
const localShapes={
 G313:{cars:2,name:'313系3000番台',layout:'semi',passage:true,join:8.987,crew:8.364,roof:3.697,
  flare:.076,base:1.008,windows:3,scheme:[[1.48,1.514,'ece4ce'],[1.516,1.755,'f47724'],[1.756,1.786,'fff1cf'],[3.087,3.172,'f57622']],
  profile:{knots:[1.008,9.69,1.107,9.778,1.298,9.831,1.849,9.851,2.014,9.827,3.11,9.68,3.414,9.587,3.529,9.53,3.605,9.424,3.674,9.286,3.697,9.133],curve:.122,rad:.224,cap:.225},
  frontWindows:[[-1.175,-.469,2.017,3.035],[-.264,.264,1.98,2.962],[.469,1.175,2.017,3.035]],pan:1},
 G211:{cars:3,name:'211系5000番台',layout:'bench',passage:true,join:9.117,crew:8.449,roof:3.67,
  flare:.073,base:1.001,windows:4,scheme:[[1.412,1.557,'197856'],[1.558,1.825,'f47a22'],[3.109,3.191,'ec7925'],[3.192,3.225,'0d7257']],
  profile:{knots:[1.001,9.747,1.164,9.812,1.464,9.823,2.008,9.823,3.463,9.726,3.562,9.647,3.648,9.547,3.67,9.427],curve:.072,rad:.162,cap:.238},
  frontWindows:[[-1.194,-.453,1.995,3.053],[-.262,.262,2.055,3.029],[.453,1.194,2.015,3.056]],pan:2,legacy:true},
 G315:{cars:4,name:'315系3000番台',layout:'bench',passage:true,join:8.828,crew:8.251,roof:3.627,
  flare:.081,base:.984,windows:2,scheme:[[3.133,3.238,'fb7821']],
  profile:{knots:[.984,9.638,1.227,9.787,1.532,9.847,1.978,9.819,3.013,9.555,3.345,9.436,3.454,9.356,3.546,9.232,3.603,9.102,3.627,8.971],curve:.166,rad:.261,cap:.251},
  frontWindows:[[-1.186,-.488,2.073,2.97],[-.276,.276,2.117,3.059],[.488,1.186,2.073,2.97]],pan:2},
 N233:{cars:10,name:'E233系1000番台',layout:'bench',windows:2,scheme:[[1.455,1.843,'00a6d6'],[3.089,3.226,'00a6d6']],pan:274},
 Y233:{cars:8,name:'E233系6000番台',layout:'bench',windows:2,scheme:[[1.418,1.531,'007e59'],[1.537,1.839,'91bb39'],[3.117,3.254,'91bb39'],[3.066,3.117,'007e59']],pan:82},
 Y205:{cars:8,name:'205系 横浜線',layout:'bench',join:9.196,crew:8.551,roof:3.649,base:.996,
  windows:2,scheme:[[1.425,1.543,'07875e'],[1.547,1.839,'95cd50'],[3.15,3.206,'07875e'],[3.206,3.298,'95cd50']],
  profile:{knots:[.996,9.766,1.126,9.802,1.849,9.817,1.989,9.813,3.368,9.773,3.482,9.756,3.561,9.689,3.626,9.55,3.649,9.419],curve:.069,rad:.118,cap:.164},
  frontWindows:[[-1.234,-.494,2.289,3.103],[-.314,1.233,2.289,3.103]],pan:18,legacy:true},
 U113:{cars:4,name:'113系 岡山',layout:'box',join:9.408,crew:8.496,roof:3.656,base:1.015,
  flare:.034,windows:4,scheme:[],paint:'ffb834',legacy:true,passage:true,
  profile:{knots:[1.015,9.737,1.37,9.798,1.968,9.815,2.083,9.819,2.924,9.701,3.174,9.63,3.389,9.566,3.533,9.498,3.631,9.401,3.656,9.339],curve:.07,rad:.106,cap:.17},
  frontWindows:[[-1.306,-.531,2.433,2.931],[-.299,.299,2.391,2.988],[.531,1.306,2.433,2.931]],pan:2},
 U223:{cars:2,name:'223系5000番台',layout:'cross',join:8.874,crew:8.262,roof:3.654,base:1.007,
  flare:.054,windows:4,passage:true,scheme:[[1.381,1.676,'c4b694'],[1.677,1.721,'3264a0'],[1.723,1.86,'e2d6bc'],[1.86,1.911,'846548']],
  profile:{knots:[1.007,9.675,1.201,9.828,1.487,9.86,1.952,9.834,2.057,9.814,3.058,9.543,3.303,9.421,3.451,9.298,3.601,9.141,3.654,9.033],curve:.144,rad:.172,cap:.197},
  frontWindows:[[-1.194,-.468,2.087,3.06],[-.238,.238,2.095,2.948],[.468,1.194,2.087,3.06]],pan:1},
 U227:{cars:2,name:'227系500番台 Urara',layout:'cross',join:8.722,crew:8.159,roof:3.658,base:.995,
  flare:.066,windows:4,passage:true,scheme:[[1.498,1.526,'965648'],[1.553,1.584,'cf8b73'],[1.626,1.665,'eca694'],[1.668,1.699,'fac28d'],[1.735,1.751,'a06b53']],
  profile:{knots:[.995,9.617,1.194,9.756,1.56,9.814,1.896,9.809,2.067,9.768,3.068,9.431,3.259,9.335,3.423,9.21,3.61,9.003,3.658,8.865],curve:.16,rad:.204,cap:.203},
  frontWindows:[[-1.207,-.504,2.219,3.059],[-.215,.215,1.976,2.867],[.504,1.207,2.219,3.059]],pan:1},
 A131:{cars:2,name:'E131系0番台',layout:'semi',join:8.925,crew:8.365,roof:3.649,base:.973,
  flare:.078,windows:2,passage:true,scheme:[[1.4,1.625,'60b9ea'],[1.626,1.715,'fcdf35'],[3.118,3.188,'fddc39'],[3.188,3.292,'6ab7e8']],
  profile:{knots:[.973,9.69,1.103,9.775,1.386,9.811,1.841,9.824,2.097,9.777,3.109,9.611,3.391,9.49,3.525,9.363,3.631,9.218,3.649,9.108],curve:.139,rad:.228,cap:.243},
  frontWindows:[[-1.206,-.525,2.037,3.019],[-.223,.223,2.005,3.049],[.525,1.206,2.037,3.019]],pan:1}
};
for(const [id,item] of Object.entries(localShapes)){
 const east=id==='N233'||id==='Y233';
 const common=east?{design:'east',longCab:true,join:8.999,crew:8.456,flare:.081,base:.962,roof:3.646,
  frontWindows:[[-1.145,1.145,2.027,3.051]]}:{design:item.legacy?'wedge':'branch',flare:0};
 const spec={id,localStock:true,body:item.paint?'white':item.legacy?'inox':'bright',
  ac:item.legacy?[[0,4.37]]:id==='G313'||id==='G315'?[[-3.478,2.813],[3.371,2.813]]:[[0,4.222]],
  ...common,...item,...branchDatums[id]};
 if(spec.paint)spec.tone=paintB3(spec.paint);
 spec.scheme=spec.scheme.map(([a,b,c])=>[a,b,paintB3(c)]);
 localShapes[id]=spec;
}
