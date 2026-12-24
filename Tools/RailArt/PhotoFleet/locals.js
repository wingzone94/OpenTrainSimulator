// Dimensions without drawings are visual estimates. For dated formations,
// service selections and remaining uncertainty see docs/UnoCalibration.md.
// The same vertices are used for the accessible cab and the passing trains.
const paintB3=hex=>hexRGB(hex).map((x,i)=>clamp((x/materials.white[i])**2.2));
// A later class may share the sculpted ends of an earlier one. The shape
// tests ask for the kin; signs, liveries and datums keep the class itself.
const kinOf=s=>s.kin||s.id;
const localShapes={
 G313:{cars:2,name:'313系3000番台',layout:'semi',passage:true,join:9.091,crew:8.536,roof:3.697,
  flare:.072,base:1.008,windows:4,body:'inox',scheme:[[1.629,1.664,'f6f4ea'],[1.665,1.868,'f4683a'],[1.869,1.899,'f8f4e9'],[3.114,3.189,'f4683a']],
  profile:{knots:[1.008,9.729,1.053,9.766,1.238,9.784,1.395,9.788,1.668,9.796,1.966,9.805,2.145,9.807,2.8,9.799,3.189,9.792,3.417,9.781,3.508,9.748,3.587,9.664,3.655,9.53,3.683,9.427,3.697,9.283],curve:0.074,rad:0.227,cap:0.188},
  frontWindows:[[-1.337,-.526,2.184,3.057],[-.299,.299,2.206,3.029],[.526,1.337,2.184,3.057]],pan:1},
 G211:{cars:3,name:'211系5000番台',layout:'bench',passage:true,join:9.337,crew:8.82,roof:3.67,
  flare:.073,base:1.001,windows:4,scheme:[[1.412,1.557,'197856'],[1.558,1.825,'f47a22'],[3.109,3.191,'ec7925'],[3.192,3.225,'0d7257']],
  profile:{knots:[1.001,9.759,1.098,9.8,1.429,9.806,1.95,9.808,2.269,9.808,3.184,9.795,3.391,9.791,3.475,9.778,3.548,9.735,3.621,9.629,3.659,9.528,3.67,9.418],curve:0.065,rad:0.146,cap:0.197},
  frontWindows:[[-1.194,-.453,1.995,3.053],[-.262,.262,2.055,3.029],[.453,1.194,2.015,3.056]],pan:2,legacy:true},
 G315:{cars:4,name:'315系3000番台',layout:'bench',passage:true,join:9.134,crew:8.68,roof:3.627,
  flare:.089,base:.984,windows:3,body:'aluminium',scheme:[],
  profile:{knots:[0.984,9.686,1.034,9.742,1.203,9.786,1.349,9.811,1.507,9.827,1.923,9.835,2.129,9.83,3.102,9.803,3.392,9.777,3.456,9.751,3.501,9.704,3.562,9.565,3.61,9.424,3.627,9.309],curve:0.091,rad:0.222,cap:0.188},
  frontWindows:[[-1.269,-.433,2.123,2.994],[-.304,.304,2.125,3.001],[.433,1.269,2.123,2.994]],pan:2},
 N233:{cars:10,name:'E233系1000番台',layout:'bench',windows:2,scheme:[[1.455,1.843,'00a6d6'],[3.089,3.226,'00a6d6']],pan:274},
 Y233:{cars:8,name:'E233系6000番台',layout:'bench',windows:2,scheme:[[1.418,1.531,'007e59'],[1.537,1.839,'91bb39'],[3.117,3.254,'91bb39'],[3.066,3.117,'007e59']],pan:82},
 Y205:{cars:8,name:'205系 横浜線',layout:'bench',join:9.348,crew:7.921,quarter:[8.478,9.223,2.032,2.952],roof:3.649,base:.996,
  windows:2,scheme:[[1.425,1.543,'04815f'],[1.547,1.839,'a3c960'],[3.15,3.206,'04815f'],[3.206,3.298,'a3c960']],
  profile:{knots:eastSections.Y205,curve:0.041,rad:0.129,cap:0.158},
  frontWindows:[[-1.234,-.494,2.289,3.103],[-.314,1.233,2.289,3.103]],pan:18,legacy:true},
 U115:{cars:3,name:'115系 D編成',jnr:true,splitSash:true,layout:'box',join:9.285,crew:8.852,driverDoor:8.516,driverLight:[8.906,9.209,2.363,2.964],roof:3.663,base:1.007,
  flare:.033,windows:4,scheme:[],paint:'ebb03b',legacy:true,passage:true,pan:2,
  profile:{knots:[1.007,9.704,1.043,9.727,1.092,9.738,1.641,9.747,2.028,9.753,2.303,9.753,2.927,9.732,3.156,9.726,3.281,9.714,3.399,9.693,3.478,9.662,3.553,9.612,3.619,9.53,3.654,9.444,3.663,9.382],curve:.068,rad:.212,cap:.229},
  frontWindows:[[-1.343,-.546,2.4,2.974],[-.276,.276,2.222,2.916],[.546,1.343,2.4,2.974]]},
 U113:{cars:4,name:'113系 B編成',jnr:true,layout:'box',join:9.306,crew:8.878,driverDoor:8.539,driverLight:[8.941,9.237,2.391,2.962],roof:3.656,base:1.015,
  flare:.031,windows:4,scheme:[],paint:'f3b145',legacy:true,passage:true,
  profile:{knots:[1.015,9.721,1.054,9.742,1.141,9.752,1.841,9.764,2.113,9.769,2.364,9.766,2.974,9.751,3.112,9.747,3.25,9.738,3.385,9.713,3.493,9.667,3.558,9.611,3.616,9.529,3.648,9.45,3.656,9.38],curve:.066,rad:.195,cap:.218},
  frontWindows:[[-1.337,-.539,2.423,2.949],[-.306,.306,2.405,2.954],[.539,1.337,2.423,2.949]],pan:2},
 U223:{cars:2,name:'223系0番台',layout:'cross',join:8.874,crew:8.262,roof:3.654,base:1.007,
  flare:.061,windows:4,passage:true,body:'inox',scheme:[[1.406,1.435,'ced2d4'],[1.437,1.72,'f6f7f4'],[1.72,1.774,'283960'],[1.774,1.821,'f5f6f2']],
  profile:{knots:[1.007,9.68,1.082,9.718,1.143,9.743,1.36,9.786,1.588,9.817,1.752,9.82,1.885,9.813,2.06,9.801,3.056,9.707,3.32,9.676,3.451,9.651,3.525,9.619,3.588,9.552,3.631,9.444,3.654,9.322],curve:.077,rad:.204,cap:.172},
  frontWindows:[[-1.194,-.468,2.087,3.06],[-.238,.238,2.095,2.948],[.468,1.194,2.087,3.06]],pan:1},
 U227:{cars:3,name:'227系500番台 Urara',layout:'cross',join:9.143,crew:8.755,roof:3.658,base:.995,
  flare:.052,windows:4,passage:true,scheme:[[1.548,1.563,'eb737d'],[1.59,1.605,'dc8680'],[1.632,1.647,'bc755a'],[1.674,1.689,'bb8156'],[1.716,1.731,'d79359'],[1.758,1.773,'efac59'],[1.8,1.815,'eec453']],
  profile:{knots:[.995,9.628,1.048,9.659,1.121,9.667,1.134,9.639,1.232,9.642,1.395,9.678,1.598,9.704,1.864,9.706,2.188,9.694,2.96,9.679,3.343,9.665,3.468,9.662,3.514,9.669,3.57,9.629,3.622,9.557,3.658,9.455],curve:.077,rad:.205,cap:.166},
  frontWindows:[[-1.323,-.501,2.199,3.187],[-.245,.245,1.961,2.972],[.501,1.323,2.199,3.187]],pan:1},
 A131:{cars:2,name:'E131系0番台',layout:'semi',join:9.153,crew:8.02,quarter:[8.55,9.13,2.232,2.916],roof:3.649,base:.973,
  flare:.078,windows:2,passage:true,scheme:[[1.4,1.625,'60b9ea'],[1.626,1.715,'fcdf35'],[3.118,3.188,'fddc39'],[3.188,3.292,'6ab7e8']],
  profile:{knots:[.973,9.664,1.042,9.705,1.231,9.75,1.398,9.779,1.794,9.795,2.07,9.793,3.129,9.751,3.373,9.737,3.466,9.723,3.534,9.685,3.599,9.616,3.64,9.513,3.649,9.4],curve:.103,rad:.198,cap:.208},
  frontWindows:[[-1.206,-.525,2.037,3.019],[-.223,.223,2.005,3.049],[.525,1.206,2.037,3.019]],pan:1}
};
// Ueno - Naoetsu. Colours and their boundaries are read from photographs of
// the front and the side of each livery, not from paint codes.
// face: rows [from z, colour] going up, for the pressed front and its corners.
// zones: [from z, to z, colour, where] on the side sheets and the door leaves.
localShapes.K115={...localShapes.U115,kin:'U115',name:'115系 しなの鉄道色',paint:'69686b',number:'S-7',plain:true,
 faceRows:[[0,'b01a30'],[1.135,'efe9e6'],[1.165,'b01a30'],[1.20,'efe9e6'],[1.23,'b01a30'],[1.265,'efe9e6'],[1.295,'b01a30'],[1.36,'525156'],[2.29,'b01a30']],
 doorTint:'48484d',skirtTint:'a3182c',
 zones:[[0,1.36,'8d8b8a'],[1.135,1.165,'efe9e6'],[1.20,1.23,'efe9e6'],[1.265,1.295,'efe9e6'],[0,9,'a9182f','end']],scheme:[]};
localShapes.N115={...localShapes.U115,kin:'U115',name:'115系 長野色',paint:'6fa6d6',number:'N-13',plain:true,
 faceRows:[[0,'eceae0'],[1.80,'46bfa6'],[1.90,'6fa6d6'],[3.02,'eef0ee']],doorTint:'eef0ee',skirtTint:'d6d8d4',
 zones:[[0,1.80,'eceae0'],[1.80,1.90,'46bfa6'],[3.02,9,'a9cbe6']],scheme:[]};
localShapes.S115={...localShapes.U115,kin:'U115',name:'115系 湘南色',cars:6,paint:'e8772e',number:'T1041',plain:true,pan:18,
 faceRows:[[0,'2c5b41'],[1.70,'e8772e'],[3.03,'2c5b41']],doorTint:'e8772e',
 zones:[[0,1.87,'2c5b41'],[3.0,9,'2c5b41']],scheme:[]};
localShapes.KSR1={...localShapes.A131,kin:'A131',name:'SR1系200番台',cars:2,windows:3,layout:'semi',face:'c9202c',
 zones:[[1.90,3.06,'8f9296']],scheme:[[1.452,1.482,'c9202c'],[1.512,1.542,'c9202c'],[3.118,3.4,'c9202c']]};
localShapes.E127={...localShapes.A131,kin:'A131',name:'ET127系',cars:2,windows:3,layout:'bench',face:null,body:'inox',
 ridge:'12a579',scheme:[]};
// Saikyo / Sotetsu through stock shares the 1000 subclass ends.
localShapes.S233={...localShapes.N233,kin:'N233',name:'E233系7000番台',scheme:[[1.455,1.843,'00a48c'],[3.089,3.226,'00a48c']],pan:324};
for(const [id,item] of Object.entries(localShapes)){
 const east=id==='N233'||id==='Y233'||id==='S233';
 const common=east?{design:'east',longCab:true,join:9.238,crew:8.012,quarter:[8.508,9.201,2.432,2.959],flare:.081,base:.962,roof:3.646,
  frontWindows:[[-1.205,1.205,2.030,3.150]]}:{design:item.legacy?'wedge':'branch',flare:0};
 branchDatums[id]=branchDatums[id]||branchDatums[item.kin];
 const spec={id,localStock:true,body:item.paint?'white':item.legacy?'inox':'bright',
  ac:item.legacy?[[0,4.37]]:id==='G313'||id==='G315'?[[-3.478,2.813],[3.371,2.813]]:[[0,4.222]],
  ...common,...item,...branchDatums[id]};
 if(spec.paint)spec.tone=paintB3(spec.paint);
 if(spec.windowBand)spec.windowBand=[spec.windowBand[0],spec.windowBand[1],paintB3(spec.windowBand[2])];
 if(spec.faceRows)spec.faceRows=spec.faceRows.map(([z,c])=>[z,paintB3(c)]);
 for(const k of ['doorTint','skirtTint'])if(spec[k])spec[k]=paintB3(spec[k]);
 if(spec.zones)spec.zones=spec.zones.map(([a,b,c,w])=>[a,b,paintB3(c),w]);
 spec.scheme=spec.scheme.map(([a,b,c])=>[a,b,paintB3(c)]);
 localShapes[id]=spec;
}
