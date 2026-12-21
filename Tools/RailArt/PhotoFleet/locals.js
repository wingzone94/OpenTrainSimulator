// Dimensions without drawings are visual estimates. For dated formations,
// service selections and remaining uncertainty see docs/UnoCalibration.md.
// The same vertices are used for the accessible cab and the passing trains.
const paintB3=hex=>hexRGB(hex).map((x,i)=>clamp((x/materials.white[i])**2.2));
const localShapes={
 G313:{cars:2,name:'313系3000番台',layout:'semi',passage:true,join:8.987,crew:8.364,roof:3.697,
  flare:.072,base:1.008,windows:3,body:'inox',scheme:[[1.544,1.574,'efece0'],[1.575,1.779,'fc6712'],[1.78,1.812,'f8f4e9'],[3.119,3.213,'f2681b']],
  profile:{knots:[1.008,9.71,1.039,9.747,1.29,9.784,1.421,9.818,1.64,9.826,1.93,9.82,2.128,9.814,3.137,9.7,3.446,9.624,3.517,9.598,3.578,9.535,3.651,9.398,3.687,9.201,3.697,9.097],curve:.09,rad:.171,cap:.193},
  frontWindows:[[-1.315,-.544,2.218,3.035],[-.299,.299,2.206,3.029],[.544,1.315,2.218,3.035]],pan:1},
 G211:{cars:3,name:'211系5000番台',layout:'bench',passage:true,join:9.117,crew:8.449,roof:3.67,
  flare:.073,base:1.001,windows:4,scheme:[[1.412,1.557,'197856'],[1.558,1.825,'f47a22'],[3.109,3.191,'ec7925'],[3.192,3.225,'0d7257']],
  profile:{knots:[1.001,9.747,1.164,9.812,1.464,9.823,2.008,9.823,3.463,9.726,3.562,9.647,3.648,9.547,3.67,9.427],curve:.072,rad:.162,cap:.238},
  frontWindows:[[-1.194,-.453,1.995,3.053],[-.262,.262,2.055,3.029],[.453,1.194,2.015,3.056]],pan:2,legacy:true},
 G315:{cars:4,name:'315系3000番台',layout:'bench',passage:true,join:8.828,crew:8.251,roof:3.627,
  flare:.089,base:.984,windows:2,body:'aluminium',scheme:[],
  profile:{knots:[.984,9.658,1.033,9.695,1.376,9.807,1.556,9.842,1.85,9.847,2.04,9.829,3.08,9.659,3.327,9.613,3.456,9.521,3.53,9.367,3.594,9.224,3.627,8.971],curve:.118,rad:.214,cap:.214},
  frontWindows:[[-1.25,-.453,2.142,2.973],[-.304,.304,2.125,3.001],[.453,1.25,2.142,2.973]],pan:2},
 N233:{cars:10,name:'E233系1000番台',layout:'bench',windows:2,scheme:[[1.455,1.843,'00a6d6'],[3.089,3.226,'00a6d6']],pan:274},
 Y233:{cars:8,name:'E233系6000番台',layout:'bench',windows:2,scheme:[[1.418,1.531,'007e59'],[1.537,1.839,'91bb39'],[3.117,3.254,'91bb39'],[3.066,3.117,'007e59']],pan:82},
 Y205:{cars:8,name:'205系 横浜線',layout:'bench',join:9.196,crew:8.551,roof:3.649,base:.996,
  windows:2,scheme:[[1.425,1.543,'07875e'],[1.547,1.839,'95cd50'],[3.15,3.206,'07875e'],[3.206,3.298,'95cd50']],
  profile:{knots:[.996,9.766,1.126,9.802,1.849,9.817,1.989,9.813,3.368,9.773,3.482,9.756,3.561,9.689,3.626,9.55,3.649,9.419],curve:.069,rad:.118,cap:.164},
  frontWindows:[[-1.234,-.494,2.289,3.103],[-.314,1.233,2.289,3.103]],pan:18,legacy:true},
 U115:{cars:3,name:'115系 D編成',jnr:true,splitSash:true,layout:'box',join:9.391,crew:8.518,roof:3.663,base:1.007,
  flare:.042,windows:4,scheme:[],paint:'f9b21e',legacy:true,passage:true,pan:2,
  profile:{knots:[1.007,9.679,1.086,9.737,1.313,9.761,1.8,9.794,2.102,9.796,2.32,9.781,2.951,9.705,3.071,9.663,3.338,9.607,3.464,9.545,3.581,9.442,3.663,9.394],curve:.092,rad:.159,cap:.231},
  frontWindows:[[-1.287,-.543,2.404,2.958],[-.263,.263,2.213,2.913],[.543,1.287,2.404,2.958]]},
 U113:{cars:4,name:'113系 B編成',jnr:true,layout:'box',join:9.408,crew:8.496,roof:3.656,base:1.015,
  flare:.034,windows:4,scheme:[],paint:'ffb834',legacy:true,passage:true,
  profile:{knots:[1.015,9.737,1.37,9.798,1.968,9.815,2.083,9.819,2.924,9.701,3.174,9.63,3.389,9.566,3.533,9.498,3.631,9.401,3.656,9.339],curve:.07,rad:.106,cap:.17},
  frontWindows:[[-1.306,-.531,2.433,2.931],[-.299,.299,2.391,2.988],[.531,1.306,2.433,2.931]],pan:2},
 U223:{cars:2,name:'223系0番台',layout:'cross',join:8.874,crew:8.262,roof:3.654,base:1.007,
  flare:.061,windows:4,passage:true,body:'inox',scheme:[[1.406,1.435,'ced2d4'],[1.437,1.72,'f6f7f4'],[1.72,1.774,'283960'],[1.774,1.821,'f5f6f2']],
  profile:{knots:[1.007,9.704,1.127,9.797,1.342,9.837,1.737,9.842,1.954,9.809,2.057,9.777,3.058,9.505,3.303,9.411,3.479,9.32,3.573,9.198,3.654,9.033],curve:.123,rad:.194,cap:.229},
  frontWindows:[[-1.194,-.468,2.087,3.06],[-.238,.238,2.095,2.948],[.468,1.194,2.087,3.06]],pan:1},
 U227:{cars:3,name:'227系500番台 Urara',layout:'cross',join:8.722,crew:8.159,roof:3.658,base:.995,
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
