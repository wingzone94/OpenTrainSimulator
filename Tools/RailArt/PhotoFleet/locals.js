// Dimensions without drawings are visual estimates. For dated formations,
// service selections and remaining uncertainty see docs/UnoCalibration.md.
// The same vertices are used for the accessible cab and the passing trains.
const paintB3=hex=>hexRGB(hex).map((x,i)=>clamp((x/materials.white[i])**2.2));
// A later class may share the sculpted ends of an earlier one. The shape
// tests ask for the kin; signs, liveries and datums keep the class itself.
const kinOf=s=>s.kin||s.id;
const localShapes={
 G313:{cars:2,name:'313系3000番台',layout:'semi',passage:true,join:9.091,crew:8.70,roof:3.697,
  flare:.072,base:1.008,windows:4,body:'inox',scheme:[[1.629,1.664,'f6f4ea'],[1.665,1.868,'f4683a'],[1.869,1.899,'f8f4e9'],[3.114,3.189,'f4683a']],
  profile:{knots:[1.008,9.729,1.053,9.766,1.238,9.784,1.395,9.788,1.668,9.796,1.966,9.805,2.145,9.807,2.8,9.804,3.189,9.795,3.417,9.752,3.508,9.685,3.587,9.557,3.655,9.34,3.683,9.22,3.697,9.13],curve:.074,rad:.227,cap:0.188},
  frontWindows:[[-1.337,-.526,2.184,3.057],[-.299,.299,2.206,3.029],[.526,1.337,2.184,3.057]],pan:1},
 G211:{cars:3,name:'211系5000番台',layout:'bench',passage:true,join:9.47,crew:8.82,roof:3.67,
  flare:.073,base:1.001,windows:4,scheme:[[1.412,1.557,'197856'],[1.558,1.825,'f47a22'],[3.109,3.225,'f47a22']],
  profile:{knots:[1.001,9.735,1.098,9.79,1.429,9.806,1.95,9.808,2.269,9.808,3.184,9.806,3.391,9.803,3.475,9.795,3.548,9.783,3.621,9.735,3.655,9.64,3.67,9.52],curve:.065,rad:.146,cap:0.197},
  frontWindows:[[-1.194,-.453,1.995,3.053],[-.262,.262,2.055,3.029],[.453,1.194,2.015,3.056]],pan:2,legacy:true},
 G315:{cars:4,name:'315系3000番台',layout:'bench',passage:true,join:9.134,crew:8.76,roof:3.627,
  flare:.089,base:.984,windows:3,body:'aluminium',scheme:[],
  profile:{knots:[.984,9.700,1.034,9.755,1.203,9.800,1.349,9.820,1.507,9.829,1.923,9.835,2.129,9.834,3.102,9.829,3.392,9.822,3.501,9.803,3.562,9.765,3.61,9.670,3.627,9.500],curve:.065,rad:.15,cap:0.188},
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
  frontWindows:[[-1.343,-.546,2.4,2.974],[-.276,.276,2.335,2.958],[.546,1.343,2.4,2.974]]},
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
  flare:.078,windows:2,passage:true,dotGrid:[.145,.095,1.760],dotRows:[[1.245,'yyyy'],[1.180,'bbby'],[1.260,'bbbby'],[1.200,'bbbby']],scheme:[[1.4,1.625,'60b9ea'],[1.626,1.715,'fcdf35'],[3.118,3.188,'fddc39'],[3.188,3.292,'6ab7e8']],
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
// Takasaki set T1040 (Commons, Series115-1000_T1040.jpg): a straight green edge, and
// the covers of the horns beside the head lamps.
localShapes.S115={...localShapes.U115,kin:'U115',name:'115系 湘南色',cars:6,paint:'dd6424',number:'T1041',plain:true,pan:18,
 faceRows:[[0,'234a39'],[1.85,'dd6424'],[3.085,'234a39']],doorTint:'dd6424',
 zones:[[0,1.85,'234a39'],[3.03,9,'234a39']],scheme:[]};
localShapes.KSR1={...localShapes.A131,kin:'A131',name:'SR1系200番台',cars:2,windows:3,layout:'semi',face:'c9202c',
 zones:[[1.90,3.06,'8f9296']],scheme:[[1.452,1.482,'c9202c'],[1.512,1.542,'c9202c'],[3.118,3.4,'c9202c']]};
localShapes.E127={...localShapes.A131,kin:'A131',name:'ET127系',cars:2,windows:3,layout:'bench',face:null,body:'inox',
 ridge:'12a579',quarter:undefined,plough:{gap:.50,bar:.57,tie:.46,b:.23,post:.67,slant:0,bottomLip:.05,hole:[-1.20,-.93,.575,.84]},scheme:[]};
// Saikyo / Sotetsu through stock shares the 1000 subclass ends.
localShapes.S233={...localShapes.N233,kin:'N233',name:'E233系7000番台',scheme:[[1.455,1.843,'00a48c'],[3.089,3.226,'00a48c']],pan:324};
// Tokaido, San'yo, Sagami and Tsurumi lines. Fronts are in trunkFaces.js.
const wide3=(b,t,cb,ct,l=.45,r=1.30,c=.225)=>[[-r,-l,b,t],[-c,c,cb,ct],[l,r,b,t]];
const kindsOf=(ja,en,back,backEn)=>({Board:['普通',ja,en],Rapid:['快速',ja,en],Special:['新快速',ja,en],Return:['普通',back,backEn]});
const westSign={kind:[0,3.36,.56,.235],to:[.895,3.33,.62,.19],d:.074};
localShapes.T113={...localShapes.U115,kin:'U115',kintaro:true,lowTyphon:true,datum:undefined,name:'113系 湘南色',cars:11,paint:'dd6424',number:'S86',plain:true,pan:292,
 faceRows:[[0,'234a39'],[1.85,'dd6424'],[3.085,'234a39']],doorTint:'dd6424',skirtTint:'73777b',
 zones:[[0,1.85,'234a39'],[3.03,9,'234a39']],scheme:[]};
// Yokosuka stock. Doors keep the datum of the older game tables.
const yokosuka113={cars:11,plain:true,scheme:[],kintaro:true,lowTyphon:true};
localShapes.Y113={...localShapes.U115,...yokosuka113,kin:'U115',name:'113系 横須賀色',paint:'eedfb8',number:'',pan:292,idle:true,
 datum:{half:1.45,doors:[-6.75,-.62,5.51],midDoors:[-6.75,0,6.75],cab:0},doorTint:'eedfb8',skirtTint:'3a3d42',blind:['1d3f86','frost'],
 faceRows:[[0,'19376a'],[1.85,'eedfb8'],[3.085,'19376a']],zones:[[0,1.85,'19376a'],[3.03,9,'19376a']]};
// Six-car Toyoda passing set. The straight cream/blue boundary on the
// 115 does not dip below the gangway as it does on the 113.
localShapes.Y115={...localShapes.U115,kin:'U115',name:'115系 横須賀色',cars:6,passing:true,
 plain:true,number:'M40',blind:['1d3f86','frost'],pan:18,paint:'eedfb8',doorTint:'eedfb8',skirtTint:'3a3d42',
 datum:{half:1.45,doors:[-6.75,-.62,5.51],midDoors:[-6.75,0,6.75],cab:0},
 faceRows:[[0,'19376a'],[1.85,'eedfb8'],[3.085,'19376a']],zones:[[0,1.85,'19376a'],[3.03,9,'19376a']],
 flare:0,lean:0,glassTint:'25313b',railGuard:true,
 hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}};
localShapes.Y217={...localShapes.N233,kin:'N233',front:'e217',name:'E217系',cars:11,pan:292,layout:'semi',idle:true,
 datum:{half:1.475,doors:[-7.27,-2.87,1.53,5.93],midDoors:[-7.2,-2.4,2.4,7.2],cab:0},capTint:'d9dad8',
 scheme:[[1.477,1.591,'1f62cf'],[1.591,1.790,'f4e3c6'],[1.790,1.849,'1f62cf'],[3.105,3.165,'f4e3c6'],[3.166,3.262,'1f62cf']]};
localShapes.Y235={...localShapes.N233,kin:'N233',front:'e235',name:'E235系1000番台',cars:11,pan:292,layout:'bench',idle:true,bandStop:true,
 datum:{half:1.475,doors:[-7.24,-2.82,1.60,6.02],midDoors:[-7.2,-2.4,2.4,7.2],cab:2},hoop:'2a3fb0',
 scheme:[[1.545,1.690,'2a3fb0'],[1.691,1.840,'f0e0b2'],[3.110,3.195,'f0e0b2'],[3.196,3.318,'2a3fb0']],
 frontWindows:[[-1.285,1.285,2.135,3.135]]};
localShapes.W113={...localShapes.U113,kin:'U113',name:'113系 更新色',cars:8,paint:'cdbfa3',number:'L01',plain:true,pan:36,
 faceRows:[[0,'cdbfa3'],[1.60,'2f5fb4'],[1.755,'cdbfa3'],[1.79,'7d6450'],[3.03,'cdbfa3']],doorTint:'cdbfa3',
 zones:[[1.60,1.72,'2f5fb4'],[1.88,3.0,'7d6450']],scheme:[]};
localShapes.T211={...localShapes.G211,kin:'G211',name:'211系3000番台',cars:10,pan:132,scheme:[[1.412,1.557,'17653f'],[1.558,1.825,'e26a1c'],[3.109,3.191,'e26a1c'],[3.192,3.225,'17653f']]};
localShapes.U227.signs={Board:['普通','宇野','UNO'],Return:['普通','岡山','OKAYAMA'],Hiroshima:['普通','広島','HIROSHIMA'],Shimonoseki:['普通','下関','SHIMONOSEKI']};
localShapes.C313={...localShapes.G313,kin:'G313',name:'313系5000番台',cars:6,pan:20,layout:'cross',signs:kindsOf('浜松','HAMAMATSU','豊橋','TOYOHASHI')};
localShapes.C313.signs.Rapid=['快速','米原','MAIBARA'];localShapes.C313.signs.Special=['新快速','米原','MAIBARA'];
localShapes.C311={...localShapes.G313,kin:'G313',front:'f311',name:'311系',cars:4,pan:4,layout:'cross',join:9.34,crew:8.66,steelCab:true,cabSeam:9.31,roof:3.66,flare:.066,base:1.0,
 profile:{knots:[1.0,9.71,1.10,9.737,1.29,9.753,1.69,9.77,2.08,9.775,2.61,9.757,3.07,9.73,3.46,9.69,3.56,9.645,3.61,9.57,3.64,9.47,3.66,9.37],curve:.06,rad:.17,cap:.19},
 frontWindows:wide3(2.09,3.08,2.06,2.90,.53,1.32,.205),signs:kindsOf('米原','MAIBARA','豊橋','TOYOHASHI'),
 scheme:[[1.629,1.664,'f6f4ea'],[1.665,1.868,'ee7326'],[1.869,1.899,'f8f4e9'],[3.114,3.189,'ee7326']],
 signAt:{kind:[0,3.31,.50,.215],to:[.935,3.27,.60,.215],d:.074,ink:'snow',tint:{新快速:'c8323a',快速:'c8323a',普通:'2c5f9e'}},
 skirt:{mat:'satin',x:9.70,b:.30,t:1.0,hole:.52,cut:.60},capTint:'eceae4'};
localShapes.W221={...localShapes.U223,kin:'U223',lean:0,flare:.075,flareZ:1.52,base:1.03,crewHalf:.255,sash:[1.85,2.95],noWcLouver:true,sideMarks:[{x:7.85,z:2.60,jr:true,mat:'sblue',size:.44,leadOnly:true}],
 ac:[[-3.4,3.5],[3.4,3.5]],midAc:[[-3.4,3.5],[3.4,3.5]],acStyle:'wau705',pantograph:{x:-6.7,style:'cross'},
 beacons:[{x:8.1,r:.046,h:.22},{x:7.9,y:.7,style:'flare'}],truckType:'cone',yawDamper:true,gearTint:'494948',noCabBay:true,
 sideSign:{bay:1,w:1.25,b:3.15,t:3.30,split:{kindW:.45,ledW:.72,gap:.08,kindColor:'254884'}},
 hiDetail:{wipers:true,lamps:true,glass:true,door:true,skirt:true,coupler:true,side:{beads:false,sill:true,prioritySeat:false},roof:true,under:true},front:'f221',name:'221系',cars:8,pan:34,plain:true,body:'white',paint:'f1eee4',join:8.90,crew:8.50,roof:3.70,
 profile:{knots:[1.0,9.70,1.06,9.745,1.25,9.775,1.60,9.785,1.92,9.775,2.5,9.70,3.0,9.61,3.30,9.54,3.45,9.48,3.55,9.40,3.62,9.28,3.70,9.14],curve:.115,rad:.25,cap:.185},
 frontWindows:wide3(2.05,3.14,2.02,2.99,.45,1.29,.215),zones:[[1.332,1.618,'a8976d'],[1.618,1.663,'245fae'],[1.663,1.716,'6b4c39']],scheme:[],
 signs:{...kindsOf('姫路','HIMEJI','米原','MAIBARA'),Kosei:['普通','近江塩津','OMI-SHIOTSU'],Namba:['普通','JR難波','JR-NAMBA'],NambaRapid:['快速','JR難波','JR-NAMBA']},signAt:westSign,skirt:{mat:'satin',x:9.70,b:.29,t:1.0,hole:.56,cut:.60},capTint:'f1eee4'};
localShapes.W223={...localShapes.U223,kin:'U223',front:'f223',name:'223系2000番台',cars:8,pan:35,
 lean:0,flare:.075,flareZ:1.50,base:.99,roof:3.635,join:8.88,crew:8.54,crewHalf:.25,crewBase:1.14,crewTop:3.11,crewWin:[.155,2.04,2.95],
 doorBase:1.14,doorTop:3.06,leafBase:1.14,leafTop:3.06,leafHead:2.90,
 sash:[2.04,2.86],bayWindows:{margin:.77,endMargin:.80,endEdge:.35,panes:5,mullions:[.19,.397,.603,.81],mullionW:.052,noCabBay:true},noCabBay:true,noWcLouver:true,
 steelTint:'e2ddd4',glassTint:'243630',skin:'tin',cabSkin:{from:8.14,mat:'tin'},bandStopX:8.14,noseFrom:8.14,
 windowBand:[1.945,2.975,'6a554c'],
 zones:[[1.760,1.844,'f0ede4'],[1.704,1.760,'6a4a3a'],[1.666,1.704,'2b62b5'],[1.455,1.666,'beb69a'],[.990,1.455,'626568','nose']],scheme:[],
 sideMarks:[{leadOnly:true,x:7.84,z:2.50,jr:true,size:.80,r:.028,mat:'porcelain'}],
 sideSign:{bay:2,midBay:2,dx:-.75,b:3.12,t:3.28,split:{kindW:.50,ledW:.70,gap:.25,kindColor:'2a78c4'}},
 doorButton:{z:2.22,offset:.11,mat:'tin',side:-1},
 profile:{knots:[.99,9.71,1.07,9.83,1.10,9.85,1.13,9.78,1.20,9.68,1.36,9.75,1.48,9.83,1.66,9.85,1.86,9.86,2.00,9.85,2.60,9.79,3.16,9.73,3.37,9.71,3.47,9.65,3.55,9.54,3.605,9.42,3.635,9.26],curve:.095,rad:.22,cap:.165},
 flushGlass:true,cabCeiling:3.30,
 frontWindows:wide3(1.94,3.22,1.93,3.04,.44,1.33,.245),
 wipers:{sym:[[.98,1.89],[.76,2.13],[.58,2.38]],extra:[[[.03,3.04],[-.04,2.86],[-.12,2.70],.072,false]],d:.072,pair:true},
 signs:{...kindsOf('姫路','HIMEJI','米原','MAIBARA'),Board:['普通','岡山','OKAYAMA'],Return:['新快速','米原','MAIBARA'],Kosei:['普通','近江塩津','OMI-SHIOTSU'],KoseiSpecial:['新快速','近江塩津','OMI-SHIOTSU']},
 signAt:{run:[-.91,3.345,.56,.22,'A0234','snow'],kind:[0,3.345,.70,.24],to:[.92,3.345,.66,.22],d:.068,ink:'amber'},
 guard:{tone:'7c7e80',b:.22,bar:.46,t:.96,gap:.27,post:1.08,slant:.14,W:1.34,low:1.14,knee:.56,x:9.72,rake:.10,lip:.12,noJumpers:true,
  box:{x:9.76,z:.44,w:.44,h:.20,d:.26,mat:'gunmetal',cover:'d6d8da',label:'2046',labelMat:'obsidian'},
  number:{text:'2046',u:1.20,z:.84,w:.18,h:.055,mat:'frost'}},
 ac:[[-3.4,3.5],[3.4,3.5]],midAc:[[-3.4,3.5],[3.4,3.5]],acStyle:'wau705',acTint:'e2e3df',
 pantograph:{x:-6.7,style:'cross'},
 beacons:[{x:8.45,y:0,style:'tube',r:.048,h:.24,mat:'gunmetal'},{x:8.55,y:.70,style:'flare',r:.028,h:.19,mat:'gunmetal',capMat:'gunmetal'}],
 gearTint:'a4a19a',yawDamperTint:'b4b2ac',sparseTrailer:true,capTint:'484a4d'};
localShapes.W225={...localShapes.U223,kin:'U223',lean:0,flare:.075,flareZ:1.50,base:.995,crewHalf:.25,crewPaint:[[1.503,1.653,'bdb598'],[1.653,1.691,'2e62b5'],[1.691,1.736,'7a543c'],[1.736,1.804,'f0eee6']],sash:[1.93,2.96],flushGlass:true,noWcLouver:true,
 guard:{gap:0,bar:.33,post:.62},sideMarks:[{x:7.91,z:2.67,jr:true,mat:'snow',size:.42,leadOnly:true}],
 ac:[[-3.4,3.5],[3.4,3.5]],midAc:[[-3.4,3.5],[3.4,3.5]],acStyle:'wau705',pantograph:{x:-6.7,style:'single'},
 beacons:[{x:8.1,r:.046,h:.22},{x:7.9,y:.7,style:'flare'}],truckType:'cone',yawDamper:true,gearTint:'494948',noCabBay:true,
 sideSign:{bay:1,w:1.25,b:3.12,t:3.28,split:{kindW:.50,ledW:.70,gap:.08,kindColor:'254884'}},
 hiDetail:{wipers:true,lamps:true,glass:true,door:true,skirt:true,coupler:true,side:{beads:false,sill:true,prioritySeat:false},roof:true,under:true},front:'f225',name:'225系0番台',cars:8,pan:34,join:8.98,crew:8.54,roof:3.68,
 profile:{knots:[.995,9.66,1.06,9.70,1.20,9.75,1.45,9.79,1.70,9.79,2.0,9.755,2.6,9.675,3.1,9.59,3.35,9.53,3.48,9.47,3.56,9.40,3.62,9.29,3.68,9.16],curve:.12,rad:.24,cap:.18},
 frontWindows:wide3(2.16,3.16,1.96,2.94,.49,1.29,.220),windowBand:[1.925,2.99,'574c44'],
 zones:[[1.503,1.653,'bdb598'],[1.653,1.691,'2e62b5'],[1.691,1.736,'7a543c'],[1.736,1.804,'f0eee6']],scheme:[],
 signs:{...kindsOf('姫路','HIMEJI','米原','MAIBARA'),Return:['新快速','米原','MAIBARA'],Kosei:['普通','近江塩津','OMI-SHIOTSU'],KoseiSpecial:['新快速','近江塩津','OMI-SHIOTSU']},signAt:{...westSign,kind:[0,3.36,.60,.225]},
 skirt:{mat:'satin',x:9.67,b:.28,t:1.0,hole:.52,cut:.56},capTint:'c9cbca'};
localShapes.W207={...localShapes.N233,kin:'N233',front:'f207',name:'207系1000番台',cars:7,pan:18,windows:2,passage:true,body:'inox',flare:0,lean:0,ac:[[-3.4,3.3],[3.4,3.3]],midAc:[[-3.4,3.3],[3.4,3.3]],acStyle:'wau705',pantograph:{style:'diamond',x:-6.4},noCabBay:true,
 hiDetail:{wipers:true,lamps:true,glass:true,door:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},roof:true,under:true},
 sideSign:{bay:2,w:1.1,b:3.10,t:3.28,split:{kindW:.38,ledW:.60,gap:.08,kindColor:'2e4975'}},base:.99,join:9.05,crew:7.95,roof:3.64,
 profile:{knots:[.99,9.69,1.05,9.735,1.30,9.76,1.62,9.775,1.88,9.77,2.4,9.72,3.0,9.655,3.35,9.61,3.46,9.575,3.54,9.51,3.60,9.41,3.64,9.27],curve:.075,rad:.20,cap:.18},
 frontWindows:wide3(2.02,3.13,2.03,2.98,.46,1.29,.215),windowBand:[1.925,2.99,'233463'],scheme:[],zones:[[1.47,1.68,'233463'],[1.68,1.75,'e4893a'],[1.75,1.82,'e9e6dc']],
 signs:{Board:['普通','姫路','HIMEJI'],Return:['普通','京都','KYOTO']},signAt:{...westSign,d:.070},skirt:{mat:'satin',x:9.69,b:.29,t:.985,hole:.54,cut:.58},capTint:'c9cbca'};
localShapes.W321={...localShapes.N233,kin:'N233',front:'f321',name:'321系',cars:7,pan:82,pantograph:{style:'cross',x:-6.46,foldedX:6.46},windows:2,passage:true,body:'inox',flare:0,lean:0,ac:[[-3.4,3.3],[3.4,3.3]],midAc:[[-3.4,3.3],[3.4,3.3]],acStyle:'wau705',noCabBay:true,
 hiDetail:{wipers:true,lamps:true,glass:true,door:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},roof:true,under:true},
 sideSign:{bay:2,w:1.1,b:3.10,t:3.28,split:{kindW:.38,ledW:.60,gap:.08,kindColor:'2e4975'}},base:.985,join:9.02,crew:7.95,roof:3.65,
 profile:{knots:[.985,9.66,1.05,9.71,1.16,9.75,1.30,9.785,1.60,9.79,2.0,9.765,2.6,9.69,3.1,9.61,3.35,9.56,3.47,9.52,3.55,9.45,3.61,9.35,3.65,9.21],curve:.105,rad:.22,cap:.18},
 frontWindows:wide3(2.09,3.14,2.06,2.98,.45,1.27,.215),windowBand:[1.925,2.99,'1d2846'],scheme:[],zones:[[1.50,1.72,'1d2846'],[1.72,1.80,'e58a3c'],[1.80,1.83,'eeeae0']],
 signs:{Board:['普通','姫路','HIMEJI'],Return:['普通','京都','KYOTO']},signAt:{...westSign,d:.070},skirt:{mat:'tin',x:9.68,b:.25,t:.98,hole:.50,cut:.50},capTint:'c9cbca'};
localShapes.E185={...localShapes.N233,kin:'N233',front:'f185',name:'185系',cars:10,pan:292,layout:'cross',windows:8,split:.30,sash:[1.92,2.82],solo:{leadRects:[[4.52,5.25],[3.51,4.22],...[ [1.61,3.11],[-.44,1.08],[-2.43,-.85],[-4.55,-2.96],[-6.70,-5.07] ].map(r=>[...r,1.92,2.82,true])],mid:[7.45,-7.45,8],post:.26},gate:.51,leafHalf:.50,leafPane:.330,leafSill:1.980,legacy:true,paint:'efeadb',flare:.060,flareZ:1.58,lean:0,base:1.0,join:8.85,crew:8.00,roof:3.62,
 profile:{knots:[1.,9.620,1.14,9.715,1.52,9.767,1.9,9.770,2.17,9.765,2.31,9.737,2.69,9.634,3.11,9.557,3.44,9.455,3.51,9.370,3.57,9.200,3.62,9.000],curve:.09,rad:.20,cap:.17},
 frontWindows:[[-1.30,-.085,2.43,3.30],[.085,1.30,2.43,3.30]],zones:[],scheme:[],slant:[-.35,'23643c'],
 plain:true,ac:[[.3,4.25]],midAc:[[0,4.25]],noWindowStickers:true,
 sideMarks:[{x:-9.15,z:2.25,jr:true,size:.48,mat:'shade',leadOnly:true}],
 sideSign:{x:4.35,midX:6.6,w:.74,b:3.08,t:3.25,quiet:true},
 hiDetail:{wipers:true,lamps:true,glass:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},roof:true,under:true},skirt:{mat:'gunmetal',x:9.66,b:.30,t:.99,hole:.50,cut:.62},capTint:'efeadb'};
localShapes.E257T={...localShapes.N233,kin:'N233',front:'e257',name:'E257系2000番台',cars:9,pan:196,layout:'cross',windows:7,split:.12,
 sash:[1.94,2.80],
 solo:{
  leadRects:[[-7.135,-5.575,1.94,2.80,true],[-5.345,-3.785,1.94,2.80,true],[-3.555,-1.995,1.94,2.80,true],[-1.765,-.205,1.94,2.80,true],[.025,1.585,1.94,2.80,true],[1.815,3.375,1.94,2.80,true]],
  mid:[8.85,-7.23,8],post:.13,mull:true
 },
 gate:.480,doorBase:1.12,doorTop:3.04,leafBase:1.12,leafTop:3.04,leafHalf:.470,leafPane:.175,leafSill:1.72,leafHead:2.86,
 flushGlass:true,glassTint:'6c928c',noWindowStickers:true,windowCorner:.038,
 paint:'f4f5f5',flare:.095,flareZ:1.48,lean:0,base:.98,join:8.55,roof:3.56,
 crew:7.82,crewHalf:.245,crewBase:1.13,crewTop:2.98,crewWin:[.15,1.95,2.80],crewNoRails:true,
 profile:{knots:[.98,9.744,1.03,9.781,1.14,9.822,1.37,9.850,1.7,9.873,2.16,9.813,2.41,9.758,2.66,9.698,2.89,9.652,3.26,9.560,3.49,9.431,3.56,9.345],curve:.180,rad:.235,cap:.17},
 frontWindows:[[-1.27,1.27,2.48,3.16]],
 wipers:[[[-.60,2.45],[-.78,2.56],[-1.12,2.67],.056,true],[[.05,2.45],[-.13,2.56],[-.47,2.67],.056,true],[[.70,2.45],[.52,2.56],[.18,2.67],.056,true]],
 zones:[[0,9,'0e76a8','odoriko'],[1.915,2.855,'23262c','strip']],scheme:[],leafZones:[[1.50,9,'0e76a8']],
 sideSign:{x:4.55,midX:-6.60,w:.72,b:2.95,t:3.10,style:'express'},
 plain:true,ac:[],midAc:[],underfloorAc:true,smoothRoof:true,roofTint:'eef0ef',roofBeads:[],roofTrimEnd:8.35,
 pantograph:{x:-6.60,reverse:false,style:'single'},
 beacons:[{x:8.15,y:0,style:'tube',r:.042,h:.21,mat:'gunmetal'}],
 truckType:'beam',yawDamper:true,gearTint:'46484b',
 undergear:{
  lead:[[-4.10,1.35,'aux'],[-2.55,1.25,'batt'],[-1.15,1.15,'box'],[.15,1.20,'tank'],[1.50,1.25,'aux'],[2.95,1.10,'valve'],[4.15,.95,'box']],
  motor:[[-4.15,1.35,'reactor'],[-2.55,1.40,'aux'],[-.65,2.20,'inverter'],[1.30,1.35,'aux'],[2.85,1.15,'valve'],[4.10,1.05,'tank']],
  trailer:[[-4.15,1.35,'aux'],[-2.60,1.25,'tank'],[-1.15,1.25,'batt'],[.25,1.35,'aux'],[1.75,1.15,'comp'],[3.05,1.10,'valve'],[4.20,.95,'box']]
 },
 hiDetail:{wipers:true,lamps:true,glass:{sunVisor:true},door:true,skirt:{hatches:false,bolts:true,wear:true},coupler:{rust:true,pipes:true,electric:false},side:{sill:true,pocket:false,sideLamps:false,prioritySeat:false,beads:false,wear:true},roof:true,under:{varied:true,wear:true}},
 skirt:{mat:'white',x:9.72,b:.24,t:.98,hole:.62,cut:.52},capTint:'f4f5f5'};
localShapes.E215={...localShapes.N233,kin:'N233',front:'f215',name:'215系',cars:10,pan:258,layout:'cross',windows:7,decks:true,split:.18,paint:'878a90',leafTint:'76324f',flare:0,base:.98,join:8.80,crew:8.02,roof:3.88,
 profile:{knots:[.98,9.70,1.05,9.745,1.40,9.775,1.90,9.785,2.35,9.745,2.75,9.645,3.10,9.51,3.40,9.35,3.62,9.18,3.76,9.03,3.84,8.92,3.88,8.82],curve:.13,rad:.27,cap:.17},
 frontWindows:[[-1.27,-.46,2.475,3.155],[-.30,.30,2.835,3.155],[.46,1.27,2.475,3.155]],zones:[[2.60,3.50,'d9d3bf'],[1.95,2.02,'c9cace']],scheme:[],
 plain:true,ac:[[5.6,1.7],[-6.9,1.7]],skirt:{mat:'white',x:9.71,b:.24,t:.975,hole:.42,cut:.50},capTint:'f0f1ef'};
localShapes.K231={...localShapes.N233,kin:'N233',front:'e231_1000',name:'E231系1000番台',cars:5,pan:10,layout:'semi',
 roof:3.655,base:1.00,flare:.078,flareZ:1.50,lean:0,join:9.40,crew:8.08,crewHalf:.265,crewBase:1.13,crewTop:3.02,
 crewWin:[.175,1.98,2.91],crewPaint:'1a9d59',crewKick:{h:.16,mat:'tin'},crewBandSkip:true,
 quarter:[8.62,9.33,2.51,3.05],quarterSplit:.5,sash:[1.93,2.90],mullions:[.38],eastWidth:[.74,.66,2.02],
 leafHead:2.84,hiBandStop:9.385,doorButton:{side:1,z:2.04,offset:.11,mat:'satin'},
 sideSign:{bay:2,midBay:2,w:.72,b:3.11,t:3.255,lamps:true},
 sideMarks:[{x:-4.94,z:1.493,jr:true,size:.56,r:.010,d:.016,mat:'frost'}],
 glassTint:'122a1e',flushGlass:true,
 skin:'white',noseTint:'dcdfe2',capTint:'7e7b77',
 profile:{knots:[1.00,9.690,1.06,9.740,1.12,9.778,1.25,9.802,1.44,9.814,1.75,9.820,2.00,9.814,2.40,9.796,2.85,9.768,3.18,9.752,3.45,9.731,3.53,9.700,3.59,9.642,3.63,9.555,3.655,9.455],curve:.045,rad:.140,cap:.165},
 frontWindows:[[-1.20,1.20,2.02,3.12]],
 wipers:[[[.14,1.99],[-.06,2.08],[-.56,2.14],.062,true],[[.88,1.99],[.68,2.08],[.18,2.14],.062,true]],
 guard:{tone:'f4f5f3',gap:0,bar:.440,post:.68,slant:.30,W:1.31,low:1.04,knee:.45,b:.240,t:.780,x:9.725,rake:.015,lip:.055,
  box:{x:9.77,z:.61,w:.42,h:.17,d:.26,mat:'gunmetal',pinMat:'cast'}},
 acStyle:'au725',roofBeads:true,
 beacons:[{x:8.68,y:-.55,style:'tube',r:.052,h:.25,mat:'gunmetal'},{x:8.68,y:.52,style:'flare',r:.024,h:.23,mat:'gunmetal',capMat:'steel'},{x:8.05,y:0,style:'whip',r:.018,h:.21,mat:'gunmetal'}],
 yawDamper:false,railGuard:true,
 undergear:{lead:[[-3.6,.90,'box'],[-1.9,1.50,'box'],[-.15,1.25,'tank'],[1.15,.72,'box'],[2.6,.68,'valve']]},
 scheme:[[1.47,1.65,'1a9d59'],[1.65,1.78,'f58b1c'],[3.09,3.26,'1a9d59']],
 signs:{Board:['','沼津','NUMAZU'],Return:['','国府津','KOZU'],Atami:['','熱海','ATAMI'],Tokyo:['','東京','TOKYO']},signAt:{to:[0,3.315,.80,.22],d:.050,ink:'sorange'}};
// Sobu line local stock. Only seen from other trains and in the hall.
localShapes.S231={...localShapes.N233,kin:'N233',front:'e231',passing:true,name:'E231系0番台',cars:10,pan:18,layout:'bench',canary:true,scheme:[[1.462,1.782,'f6cf1f'],[3.090,3.232,'f6cf1f']],
 signs:{Board:['','三鷹','MITAKA'],Return:['','千葉','CHIBA']},signAt:{to:[.20,3.33,.80,.205],run:[-.80,3.33,.48,.17,'1351C','sorange'],d:.058,ink:'sorange'}};
localShapes.K233={...localShapes.N233,kin:'N233',name:'E233系3000番台',cars:5,pan:10,layout:'semi',scheme:[[1.455,1.655,'1f9a5c'],[1.662,1.843,'ee7f2a'],[3.085,3.150,'ee7f2a'],[3.152,3.235,'1f9a5c']],
 signs:{Board:['普通','沼津','NUMAZU'],Return:['普通','国府津','KOZU'],Atami:['普通','熱海','ATAMI'],Tokyo:['普通','東京','TOKYO']}};
// Side elevation of KuHa E130-1 (RailFile), scaled by its 4.94 m door pitch: the white
// end is .31 m deep, the guard's window .78 m wide.
const e131Cab={join:9.49,crew:8.16,quarter:[8.67,9.43,2.205,2.825]};
localShapes.M131={...localShapes.A131,kin:'A131',name:'E131系500番台',cars:4,pan:2,layout:'bench',rim:'2f8fd0',dotGrid:[.132,.081,1.757],dotRows:[[1.090,'wwc'],[1.155,'wccc'],[.960,'ccc'],[1.265,'cc-ccc'],[1.215,'ccccc']],
 scheme:[[1.40,1.56,'1f6fb8'],[1.56,1.715,'5fbbe4'],[3.118,3.292,'2f8fd0']],signs:{Board:['','橋本','HASHIMOTO'],Return:['','茅ケ崎','CHIGASAKI']}};
localShapes.B131={...localShapes.A131,kin:'A131',name:'E131系1000番台',cars:3,pan:2,layout:'bench',flare:0,rim:'2f8fd0',flushDoor:true,dotGrid:[.146,.098,1.765],dotRows:[[1.185,'yyyy'],[1.130,'yyyy'],[1.055,'rryy'],[.980,'rryy']],
 frontWindows:[[-1.165,-.525,2.037,3.019],[-.223,.223,2.005,3.049],[.525,1.165,2.037,3.019]],
 scheme:[[1.40,1.55,'f0c62c'],[1.56,1.715,'4fb2e2'],[3.118,3.205,'f0c62c'],[3.206,3.292,'4fb2e2']],signs:{Board:['','扇町','OGIMACHI'],Sea:['','海芝浦','UMI-SHIBAURA'],Return:['','鶴見','TSURUMI']}};
// Limited expresses of the Tokaido and San'yo lines, December 2026.
const expressBase={...localShapes.N233,kin:'N233',layout:'cross',plain:true,scheme:[]};
localShapes.C373={...expressBase,front:'x373',name:'373系',cars:3,pan:2,windows:6,split:.026,sash:[1.94,2.87],noCabBay:true,glassTint:'332c24',flushGlass:true,noWindowStickers:true,
 leafPane:.11,leafSill:1.92,leafHead:2.88,crewHalf:.25,crewWin:[.155,1.98,2.91],
 sideBeads:{low:[1.12,1.24,1.36,1.48,3.04,3.16],mid:[]},
 sideSign:{x:4.38,midX:5.12,w:.70,b:3.02,t:3.16,quiet:true},
 hiDetail:{...localShapes.E257T.hiDetail,coupler:{electric:true,pipes:true,rust:true},side:{sill:true,wear:true,beads:false,prioritySeat:false}},
 gearTint:'585652',truckType:'cone',yawDamper:true,paint:'f1f1ee',flare:.05,flareZ:1.55,lean:0,base:.98,join:8.85,crew:8.28,roof:3.64,
 profile:{knots:[.98,9.765,1.25,9.793,1.6,9.800,2.1,9.797,2.9,9.785,3.13,9.765,3.25,9.690,3.35,9.490,3.45,9.200,3.55,9.000,3.64,8.890],curve:.13,rad:.28,cap:.18},
 frontWindows:wide3(2.02,3.10,2.10,2.96,.44,1.27,.200),zones:[[0,9,'d2d5d8','tail'],[1.81,2.98,'55555a'],[1.53,1.81,'f6f6f3'],[1.63,1.78,'e8772e'],[1.55,1.59,'e8772e']],noseFrom:7.45,
 crewPaint:[[1.16,1.81,'f6f6f3'],[1.81,2.98,'55555a'],[1.63,1.78,'e8772e'],[1.55,1.59,'e8772e']],
 leafZones:[[0,9,'d2d5d8'],[1.81,2.98,'55555a'],[1.53,1.81,'f6f6f3'],[1.63,1.78,'e8772e'],[1.55,1.59,'e8772e']],
 ac:[[0,4.95]],midAc:[[0,4.95]],acStyle:'wau705',skirt:{mat:'satin',x:9.69,b:.20,t:.98,hole:.52,cut:.56},capTint:'f1f1ee'};
localShapes.C383={...expressBase,front:'x383',name:'383系 しなの',cars:6,pan:10,windows:6,split:.07,sash:[1.81,2.67],
 solo:{
  leadRects:[[-5.48,-4.53],[-4.34,-2.40],[-2.21,-.27],[-.08,1.86],[2.05,3.99],[4.18,6.12]],
  midRects:[[-7.40,-6.48],[-6.30,-4.36],[-4.18,-2.24],[-2.06,-.12],[.06,2.00],[2.18,4.12],[4.30,6.24]],
  mull:false,
  extra:{lead:[[-8.50,-8.12,1.85,2.63,1]],mid:[[8.55,9.05,1.85,2.63,1]]}
 },
 gate:.480,doorBase:1.12,doorTop:2.92,leafBase:1.12,leafTop:2.91,leafHalf:.470,leafPane:.170,leafSill:1.82,leafHead:2.72,
 body:'bright',steelTint:'d6d8db',glassTint:'222c2e',noWindowStickers:true,windowCorner:.035,flare:.145,flareZ:1.75,lean:.095,leanZ:2.75,base:.91,join:7.68,cabCeiling:2.86,roofTrimEnd:6.45,
 crew:7.42,crewHalf:.24,crewBase:1.16,crewTop:2.78,crewWin:[.14,2.02,2.67],crewNoRails:true,
 crewPaint:[[1.16,1.730,'f0f0ed'],[1.730,2.78,'585b5e'],[1.592,1.712,'ee7a2c'],[1.532,1.560,'ee7a2c']],
 roof:3.37,noseFrom:6.51,noseTint:'f0f0ed',capTint:'f0f0ed',
 profile:{knots:[.91,9.87,1.04,9.95,1.18,9.98,1.36,9.91,1.57,9.78,1.81,9.57,2.11,9.30,2.41,9.02,2.71,8.73,2.88,8.53,3.04,8.29,3.18,8.05,3.29,7.84,3.37,7.70],curve:.17,rad:.30,cap:.15},
 frontWindows:[[-1.14,1.14,1.79,2.79]],
 zones:[
  [0,1.514,'f0f0ed','nose'],[1.730,2.78,'585b5e','nose'],[2.78,9,'f0f0ed','nose'],
  [1.730,2.732,'55585b','tail'],[2.732,2.762,'f6f6f4','tail'],[2.762,9,'8f9397','tail'],
  [1.514,1.730,'f0f0ee'],[1.592,1.712,'ee7a2c'],[1.532,1.560,'ee7a2c']
 ],
 leafZones:[[1.730,2.89,'55585b'],[2.885,2.91,'d8dada'],[1.514,1.730,'f0f0ee'],[1.592,1.712,'ee7a2c'],[1.532,1.560,'ee7a2c']],
 sideSign:{x:-5.05,midX:5.75,w:.56,b:2.80,t:2.93,style:'express'},
 sideBeads:{tint:'cfd2d5',low:[1.05,1.18,1.31,1.43],mid:[1.88,2.04,2.20,2.36,2.52,2.66],thickness:.011,depth:.0125},
 sideMarks:[{x:-8.65,z:1.22,jr:true,size:.55,mat:'sorange',leadOnly:true}],
 wipers:{sym:[[.58,1.77],[.84,2.03],[1.08,2.30]],d:.062,pair:true},
 guard:{tone:'8a8e92',gap:0,bar:.76,post:1.16,W:1.18,low:1.00,knee:.66,t:.84,b:.18,x:9.54,rake:.14,lip:.07,bottomLip:.045,solid:true},
 ac:[[0,4.35]],midAc:[[0,4.35]],acStyle:'cau714',acTint:'dfe1df',acCapTint:'cfd1cf',
 pantograph:{x:7.55,reverse:false,style:'single'},
 beacons:[{x:7.05,y:0,style:'tube',r:.046,h:.23,mat:'gunmetal'},{x:7.24,y:.24,style:'flare',r:.038,h:.12,mat:'gunmetal',capMat:'gunmetal'}],
 truckType:'cone',wheelR:.405,yawDamper:true,bogieTint:'4d4843',railGuard:'plow',gearTint:'4a4845',
 undergear:{
  lead:[[-4.2,1.25,'aux'],[-2.75,1.40,'batt'],[-1.25,1.25,'box'],[.10,1.20,'tank'],[1.40,1.15,'comp'],[2.65,1.10,'valve'],[3.85,1.05,'box']],
  motor:[[-4.1,1.35,'reactor'],[-2.50,1.55,'box'],[-.45,2.30,'inverter'],[1.45,1.20,'valve'],[2.80,1.25,'box'],[4.10,1.10,'tank']],
  trailer:[[-4.1,1.25,'tank'],[-2.65,1.35,'aux'],[-1.15,1.30,'batt'],[.25,1.20,'box'],[1.55,1.15,'comp'],[2.85,1.15,'valve'],[4.10,1.15,'box']]
 }
};
localShapes.C85={...expressBase,front:'x85',name:'HC85系 ひだ',cars:4,pan:0,windows:7,split:.46,sash:[2.00,2.84],solo:{lead:[3.67,-8.88,7],mid:[8.88,-4.70,7],post:.13,mull:false},gate:.570,leafHalf:.560,leafPane:.185,leafSill:1.760,paint:'eff0ef',flare:0,lean:0,base:.98,join:8.60,crew:7.58,crewHalf:.28,crewPaint:'eff0ef',noWindowStickers:true,yawDamper:true,yawDamperTint:'c8cdd2',
 sideSign:{x:2.74,midX:-4.0,w:.76,b:3.14,t:3.27,style:'express'},sideMarks:[{x:4.52,z:2.48,text:'HYBRID',w:.74,h:.10,mat:'shade',leadOnly:true}],
 hiDetail:{glass:true,wipers:true,lamps:true,door:true,skirt:true,coupler:{electric:true,pipes:true},side:{sill:true,prioritySeat:false,beads:false},under:true,roof:true},roof:3.64,
 profile:{knots:[.98,9.79,1.22,9.82,1.60,9.835,1.85,9.85,2.15,9.835,2.49,9.803,2.87,9.757,3.09,9.705,3.285,9.645,3.43,9.535,3.53,9.30,3.59,8.97,3.64,8.67],curve:.17,rad:.26,cap:.17},
 frontWindows:[[-1.25,-.42,2.02,3.16],[-.29,-.035,2.02,3.10],[.035,.29,2.02,3.10],[.42,1.25,2.02,3.16]],zones:[[1.92,2.92,'2a2c30','panes'],[3.05,3.13,'e8602c','strip85'],[1.04,3.07,'e8602c','arcline'],[1.130,1.178,'e8602c','foot85'],[1.040,1.088,'e8602c','foot85']],leafZones:[[0,3.05,'eff0ef']],leafEndZones:[[0,2.68,'eff0ef'],[2.68,2.78,'e8602c']],noseFrom:9.0,
 ac:[[.45,4.36]],midAc:[[.45,4.36]],skirt:{mat:'satin',x:9.71,b:.27,t:.98,hole:.52,cut:.54},capTint:'3a2226',faceRows:[[0,'eff0ef'],[3.262,'3a2226']]};
localShapes.H7000={...expressBase,front:'x7000',name:'HOT7000系 スーパーはくと',cars:5,pan:0,windows:7,split:.08,sash:[1.98,2.76],solo:{lead:[2.29,-6.21,6],mid:[5.33,-7.43,7],post:.045,mull:false,extra:{lead:[[4.12,5.20,2.00,2.74]]}},gate:.480,leafHalf:.470,leafPane:.190,leafSill:1.985,body:'bright',steelTint:'8f9194',flare:.105,lean:.135,flareZ:1.80,leanZ:1.80,base:.98,join:8.00,crew:0,roof:3.45,noseFrom:3.55,
 sideBeads:{low:[1.22,1.35,1.48,2.91,2.98,3.05],mid:[]},
 sideSign:{x:-6.94,midX:-8.98,w:.69,b:2.46,t:2.68,style:'express'},
 hiDetail:{wipers:true,glass:true,lamps:true,side:{sill:true,beads:false,prioritySeat:false},roof:true,under:true},
 wipers:{sym:[[.42,2.05],[.55,2.15],[.88,2.43]]},noseTint:'2450b4',
 profile:{knots:[.98,9.74,1.05,9.83,1.20,9.90,1.42,9.92,1.68,9.87,1.95,9.76,2.25,9.57,2.6,9.27,2.9,8.98,3.1,8.77,3.27,8.57,3.39,8.36,3.45,8.14],curve:.24,rad:.40,cap:.15},
 frontWindows:[[-1.10,1.10,2.15,3.00]],zones:[[0,1.80,'eceef0','nose'],[1.80,9,'2450b4','nose'],[1.90,2.84,'2c2d30','panes'],[1.60,1.71,'2450b4'],[1.88,2.86,'e5608b','chizu']],leafZones:[[1.60,1.71,'2450b4']],
 ac:[],midAc:[],smoothRoof:true,skirt:{mat:'gunmetal',x:9.70,b:.25,t:.98,hole:.50,cut:.50},capTint:'c5c8ca'};
localShapes.W285={...expressBase,front:'x285',name:'285系 サンライズエクスプレス',cars:7,pan:20,windows:6,decks:true,split:.24,deckHead:3.717,sash:[2.724,3.681],solo:{lead:[5.60,-1.80,4],mid:[6.00,-6.00,6],post:.36,mull:false,low:{lead:[5.60,-1.80,4],mid:[3.60,-4.80,4],z:[1.32,1.98],post:.42}},gate:.480,leafHalf:.470,leafPane:.170,leafSill:1.985,paint:'eedfbc',flare:0,lean:0,base:.98,join:8.70,crew:7.95,roof:4.09,
 // Nearly vertical gangway doors, rolled shoulders above the door heads.
 profile:{knots:[.98,9.742,1.09,9.798,1.33,9.818,1.53,9.813,1.77,9.789,2.18,9.786,2.62,9.785,2.85,9.784,2.935,9.783,3.065,9.780,3.19,9.760,3.31,9.700,3.505,9.500,3.715,9.240,3.85,9.055,3.98,8.886,4.053,8.785,4.09,8.710],curve:.169,rad:.389,cap:.260,cheeks:true},
 frontWindows:[[-.944,-.016,3.24,3.735],[.016,.944,3.24,3.735]],cabHalf:.994,cabCeiling:3.781,
 flushGlass:true,roofTint:'ede0c2',roofTrimEnd:5.945,
 section:{smooth:true,knots:[[.98,.066],[1.32,.008],[1.55,0],[2.78,0],[3.13,.025],[3.38,.067],[3.58,.114],[3.68,.151],[3.91,.214],[4.09,.28]]},
 smoothRoof:true,crewWin:[.116,2.11,2.783],
 wipers:{sym:[[.283,3.215],[.553,3.390],[.985,3.425]],d:.052},
 crewHalf:.241,crewNoRails:true,crewBase:1.13,crewTop:2.938,
 zones:[[2.402,3.78,'9f2c3a','tail'],[2.357,2.402,'c19d56','tail']],leafZones:[[2.402,9,'9f2c3a'],[2.357,2.402,'c19d56']],noseFrom:5.94,
 ac:[[-6.9,1.7]],midAc:[[6.9,1.7]],beacons:[{style:'rod',x:3.54,y:.68,h:.124}],capTint:'eedfbc',
 hiDetail:{skirt:{hatches:[[.822,.625,.338,.326]]},coupler:true},
 guard:{tone:'9d2b40',gap:.532,bar:.408,post:.590,slant:.019,W:1.295,low:1.108,b:.237,t:.874,knee:.852,box:{mat:'satin',w:.419,h:.331,d:.302,x:9.763,z:.507},noJumpers:true,rake:.033,lip:.163,bottomLip:.163,x:9.652}};
// Trains that are only met on the way. Fronts are in passingFaces.js.
const metroStock={...localShapes.W207,passing:true,windowBand:undefined,layout:'bench',passage:false,cars:10,pan:18,flare:0,windows:2,body:'aluminium',skin:'aluminium',base:1.0,join:9.14,crew:8.30,roof:3.65,
 datum:{half:1.40,doors:[-7.62,-2.86,1.90,6.66],midDoors:[-7.2,-2.4,2.4,7.2],cab:2},signs:undefined,signAt:undefined,lean:0,
 profile:{knots:[1.0,9.70,1.06,9.735,1.40,9.755,1.90,9.750,2.4,9.700,3.0,9.615,3.3,9.560,3.45,9.515,3.55,9.44,3.61,9.33,3.65,9.18],curve:.085,rad:.20,cap:.17},
 frontWindows:[[-1.18,-.50,2.15,3.20],[-.41,.04,2.20,3.28],[.14,1.18,2.15,3.20]],skirt:{mat:'tin',x:9.68,b:.28,t:.98,hole:.52,cut:.52},capTint:'c6c8c9'};
localShapes.P05={...metroStock,front:'m05',name:'東京メトロ05系',scheme:[[1.600,1.790,'6fc0df'],[1.795,1.955,'27429c'],[3.12,3.20,'6fc0df']]};
localShapes.P07={...metroStock,front:'m07',name:'東京メトロ07系',datum:undefined,body:'bright',skin:'satin',scheme:[[1.590,1.645,'2b3f8f'],[1.660,1.850,'58aee2'],[3.12,3.20,'58aee2']]};
localShapes.P15={...metroStock,front:'m15',name:'東京メトロ15000系',datum:undefined,body:'bright',skin:'white',noseTint:'3fa3dc',triple:true,wideDoor:.905,gate:.911,leafHalf:.4525,leafPane:.330,leafBelt:[[1.700,1.862,'22306f']],flushGlass:true,frontWindows:[[-1.165,-.768,2.195,3.030],[-.672,-.050,1.945,3.030],[.046,1.165,2.195,3.030]],sash:[1.915,2.925],windows:3,split:.20,capTint:'1b1d21',capEdge:[1.165,'3fa3dc'],
 scheme:[],lean:0,
 profile:{knots:[1.0,9.72,1.06,9.755,1.40,9.79,1.80,9.785,2.3,9.71,2.9,9.575,3.2,9.49,3.42,9.40,3.54,9.31,3.61,9.20,3.65,9.05],curve:.11,rad:.27,cap:.17}};
localShapes.P50={...metroStock,front:'m50',name:'営団5000系',legacy:true,body:'inox',skin:'inox',join:9.36,crew:8.55,scheme:[[1.825,1.965,'4a9fd4']],bareFoot:true,wipers:[[[.86,2.085],[.97,2.190],[1.14,2.350],.062,true]],
 profile:{knots:[1.0,9.735,1.06,9.755,1.40,9.765,1.90,9.765,2.4,9.755,3.0,9.735,3.3,9.720,3.45,9.700,3.55,9.65,3.61,9.57,3.65,9.45],curve:.055,rad:.17,cap:.20},
 frontWindows:wide3(2.165,2.805,2.165,2.805,.505,1.190,.205),
 hiDetail:{glass:true,side:{beads:{zs:[1.10,1.17,1.24,1.31,1.38,1.45,1.52,1.59,1.66,1.73],mat:'satin'},prioritySeat:false}}};
localShapes.PKQ={...metroStock,front:'kq',name:'京急1000形',layout:'cross',windows:3,cars:8,paint:'c8202f',skin:'white',plain:true,
 datum:{half:1.40,doors:[-7.0,-.35,6.30],midDoors:[-7.0,0,7.0],cab:2},body:'white',zones:[[2.02,2.98,'f0ead6','keikyu']],scheme:[],crew:8.70,
 profile:{knots:[1.0,9.665,1.06,9.690,1.40,9.745,1.95,9.755,2.035,9.742,2.092,9.615,3.0,9.475,3.3,9.413,3.50,9.352,3.595,9.265,3.65,9.170],curve:.085,rad:.20,cap:.17},capTint:'b9bcbf',frontWindows:[[-1.235,-.575,2.105,3.050],[-.410,1.235,2.105,3.050]],
 guard:{tone:'dfe2e4',gap:0,bar:.385,post:.645,slant:.01,W:1.300,low:1.060,knee:.37,b:.255,t:.985,x:9.690,noJumpers:true}};
localShapes.P257={...localShapes.N233,kin:'N233',layout:'cross',windows:7,sash:[1.94,2.800],solo:{lead:[5.55,-6.65,7],mid:[8.75,-7.10,8],post:.14,mull:true},gate:.480,leafHalf:.470,leafPane:.180,leafSill:1.72,leafHead:2.86,flushGlass:true,flare:.095,flareZ:1.48,base:.98,roof:3.56,scheme:[],plain:true,ac:[],midAc:[],underfloorAc:true,smoothRoof:true,roofBeads:[],roofTint:"eef0ef",leafZones:null,split:.20,passing:true,front:'e2575',name:'E257系500番台',datum:{half:1.473,doors:[-8.7,6.95],midDoors:[-8.8],cab:2},cars:5,pan:10,paint:'f3f3ef',noseTint:'f1b51f',noseFrom:8.95,leafTint:'f0b818',lean:0,leanZ:2.80,join:8.70,crew:7.89,crewHalf:.245,crewWin:[.15,1.95,2.80],
 wipers:{sym:[[.99,2.31],[.86,2.49],[.54,3.06]],pair:true},
 sideSign:{x:4.85,midX:-6.58,w:.72,b:2.96,t:3.13,style:'express'},
 truckType:'beam',gearTint:'46484b',noWindowStickers:true,
 hiDetail:{...localShapes.E257T.hiDetail,coupler:{rust:true,pipes:true,electric:true}},
 profile:{knots:[.98,9.700,1.18,9.775,1.65,9.800,1.95,9.792,2.35,9.743,2.79,9.660,3.05,9.638,3.38,9.572,3.53,9.440,3.56,9.370],curve:.145,rad:.235,cap:.17},
 frontWindows:wide3(2.39,3.20,2.20,3.07,.49,1.28,.175),zones:[[0,9,'f1b51f','nose'],[0,1.925,'4e70b8','panes'],[1.925,2.870,'2c2f36','panes']],
 skirt:{mat:'white',x:9.71,b:.25,t:.98,hole:.52,cut:.52,tint:'f1b51f'},capTint:'f1b51f'};
localShapes.P259={...expressBase,flare:.07,flareZ:1.48,beacons:[{x:-5.5,r:.14,h:.075,mat:'satin',onMid:true},{x:4.85,r:.04,h:.19,mat:'white'}],noseFrom:7.05,ac:[],midAc:[],underfloorAc:true,smoothRoof:true,roofBeads:[],skirt:{mat:'white',x:9.72,b:.25,t:.98,hole:.50,cut:.50},passing:true,dome:true,front:'e259',name:'E259系',datum:{half:1.473,doors:[-8.90,5.45],midDoors:[-8.95,8.95],cab:2},cars:6,pan:20,windows:5,body:'white',steelTint:null,base:.98,split:.06,sash:[1.83,2.57],solo:{lead:[3.50,-6.60,5],mid:[6.95,-6.60,6],post:.014,mull:false},gate:.480,leafHalf:.470,leafPane:.225,leafSill:1.960,leafZones:null,
 paint:'eceeef',noseTint:'eff1f2',lean:0,join:8.30,crew:6.60,crewHalf:.26,crewWin:[.155,2.10,2.78],roof:3.655,
 flushGlass:true,noWindowStickers:true,gearTint:'3a3c40',truckType:'beam',
 hiDetail:{...localShapes.E257T.hiDetail,door:false,glass:false,side:{sill:true,pocket:false,beads:false,prioritySeat:false,wear:true}},
 profile:{knots:[.98,9.815,1.1,9.840,1.9,9.870,2.29,9.862,2.675,9.830,3.,9.780,3.225,9.700,3.35,9.580,3.42,9.470,3.56,9.100,3.655,8.700],curve:.10,rad:.44,cap:.16},
 zones:[[1.81,3.13,'1c1f24','panes'],[3.13,9,'d42838','narita'],[0,1.12,'c9cdd1','tail']],frontWindows:[[-.70,.70,2.60,3.10]],capTint:'eff1f2'};
// 209 series: the narrow straight body and the wide one of the 500 subclass.
const narrow209={...metroStock,front:'k209',layout:'bench',skin:'porcelain',body:'bright',join:9.46,crew:7.95,roof:3.645,
 datum:{half:1.40,doors:[-7.41,-2.47,2.47,6.35],midDoors:[-7.41,-2.47,2.47,7.41],cab:2},
 profile:{knots:[1.0,9.738,1.06,9.757,1.25,9.776,1.70,9.785,2.11,9.781,2.55,9.768,2.98,9.746,3.20,9.726,3.41,9.694,3.50,9.663,3.57,9.620,3.62,9.545,3.645,9.440],curve:.075,rad:.18,cap:.17},
 frontWindows:[[-1.16,1.16,2.02,3.16]],capTint:'eceded',skirt:{mat:'gunmetal',x:9.68,b:.30,t:.98,hole:.62,cut:.52},signAt:{to:[0,3.335,.74,.180],run:[-.80,3.335,.36,.150,'07A','snow'],d:.040,ink:'snow'}};
const sky209=[[1.485,1.745,'45aede']],skyBand=[[1.465,1.785,'45aede'],[3.10,3.20,'45aede']];
// Doors, crew door, windows, roof unit and bands were scaled from a side
// elevation (RailFile, KuHa 209-2107) by its 4.94 m door pitch, 28 Dec 2026.
// The crew door stands against the front, the last passenger door close behind it, on
// every narrow 209: 2100s photographed at Chiba, 0s at Saitama-Shintoshin.
const narrowFlank={datum:{half:1.40,doors:[-7.72,-2.80,2.12,7.02],midDoors:[-7.41,-2.47,2.47,7.41],cab:2},crew:8.79,crewHalf:.285,windows:1,paneWidth:2.10,sash:[1.97,2.93],
 sideJR:5.93,sideInk:'gunmetal',hiBandStop:9.385,bandToFace:true};
localShapes.P209={...narrow209,...narrowFlank,name:'京浜東北線 209系0番台',sash209:[[1.525,1.800,'45aede']],unit209:'71',scheme:[[1.520,1.830,'4fb0dc'],[3.055,3.200,'4fb0dc']],
 datum:{half:1.40,doors:[-7.72,-2.80,2.12,7.02],midDoors:[-7.41,-2.47,2.47,7.41],cab:2},crew:8.79,crewHalf:.285,body:'roof',windows:1,paneWidth:2.10,sash:[1.97,2.93],
 ac:[[-.55,3.9]],midAc:[[0,3.9]],bogieTint:'7d766c',gearTint:'8d867b',smoothRoof:true,sideJR:5.93,sideInk:'gunmetal',noseTint:'f1f2f1',
 beacons:[{x:8.35,mat:'steel',h:.24},{x:-7.5,style:'fin',onMid:false}],
 guard:{tone:'596069',gap:0,bar:.375,post:1.17,slant:.10,W:1.300,low:1.23,knee:.36,b:.215,t:.965,x:9.700},
 signs:{Board:['快速','大船','OFUNA'],Return:['快速','大宮','OMIYA']},
 signAt:{run:[-.86,3.335,.34,.150,'07A','jade'],kind:[-.36,3.335,.24,.185],to:[.03,3.335,.50,.185],line:[.78,3.335,.46,.150,'京浜東北線','KEIHIN-TOHOKU LINE'],tint:{各停:'2b7fc0',快速:'d8432b'},d:.040,ink:'snow'}};
localShapes.P2099={...narrow209,...narrowFlank,name:'209系900番台',sash209:sky209,unit209:'90',scheme:skyBand,signs:{Board:['','大船','OFUNA']}};
localShapes.P2092={...narrow209,...narrowFlank,name:'209系2000番台',cars:4,pan:2,sash209:[[1.625,1.755,'f5d23c'],[1.485,1.622,'2a6fc0']],unit209:'03',
 scheme:[[1.465,1.620,'2a6fc0'],[1.625,1.785,'f5d23c'],[3.10,3.20,'2a6fc0']],signs:{Board:['','千葉','CHIBA']},signAt:{...narrow209.signAt,ink:'sorange'}};
localShapes.S2095={...localShapes.S231,name:'209系500番台',signs:{Board:['','三鷹','MITAKA']}};
localShapes.K2095={...localShapes.S231,name:'京浜東北線 209系500番台',canary:'45aede',scheme:[[1.462,1.782,'45aede'],[3.090,3.232,'45aede']],signs:{Board:['','大宮','OMIYA']}};
// Boso colours of the E233 and the suburban E231 beside the Yokosuka Line.
localShapes.H233={...localShapes.N233,passing:true,kin:'N233',name:'E233系 房総色',cars:6,pan:18,scheme:[[1.455,1.665,'2a6fc0'],[1.672,1.843,'f5d23c'],[3.085,3.150,'f5d23c'],[3.152,3.235,'2a6fc0']],signs:{Board:['普通','千葉','CHIBA']}};
localShapes.K2095.signs={...localShapes.K2095.signs,Return:['','大船','OFUNA']};localShapes.S2095.signs={...localShapes.S2095.signs,Return:['','千葉','CHIBA']};
// Keihin-Tohoku, Yamanote, Chuo, Ome, Sobu local, Tsurumi and Nambu branch
// stock. Colours and proportions are read from photographs; no drawings.
const steel105={...localShapes.Y205,kin:'Y205',like:'Y205',scheme:[],quarter:null,crew:8.62,capTint:undefined};
localShapes.M205={...localShapes.Y205,kin:'Y205',like:'Y205',name:'205系 山手線',cars:11,unit:'M28',signs:{Board:['','山手線','YAMANOTE LINE']},
 own:{pan:292,scheme:[[1.455,1.845,'86c232'],[3.206,3.298,'86c232']]}};
localShapes.C201={...steel105,oldSteel:true,roofTint:'8b8f90',smoothRoof:true,frontWindows:[[-1.210,-.500,2.480,3.420],[-.400,1.190,2.480,3.010]],typeBox:{w:1.10,b:1.385,t:1.955,iw:.80,ih:.325,z:1.690},wipers:[[[-.62,2.40],[-.74,2.52],[-.98,2.86],.055,true],[[.12,2.40],[.32,2.46],[.72,2.56],.055,true]],front:'f201',name:'201系',cars:10,sideJR:7.72,paint:'f0641c',
 guard:{tone:'c9cccd',gap:0,bar:.430,post:1.02,slant:.10,W:1.345,low:1.24,knee:.40,b:.225,t:.965,x:9.715},
 signs:{Board:['','東京','TOKYO'],Return:['','高尾','TAKAO'],Special:['中央特快','高尾','TAKAO'],Ome:['','青梅','OME']},signAt:{type:[1.690,.80,.325,.113],to:[.86,3.240,.60,.215],run:[-.855,3.255,.52,.150,'37H','bud'],d:.052,ink:'snow'},own:{pan:146}};
// Painted steel cars: no beading, separate two-tier sashes, a silver frame
// round the three front lights and pale run and destination blinds.
const old105={...steel105,oldSteel:true,noBeads:true,roofTint:'7f8385',smoothRoof:true,capTint:undefined,sash:[1.985,2.865],bareFoot:true,front:'f103',
 frontWindows:[[-1.150,-.420,2.235,2.905],[-.375,.375,2.235,2.905],[.420,1.150,2.235,2.905]],
 flushGlass:true,wipers:{extra:[[[.840,2.125],[.930,2.260],[1.060,2.480]]],d:.064,pair:false},
 signAt:{to:[.830,3.205,.62,.225],run:[-.835,3.205,.50,.185,'07M','seam'],d:.034,ink:'seam',pale:true}};
localShapes.B103={...old105,name:'103系 鶴見線',cars:3,paint:'f0b41c',signs:{Board:['','扇町','OGIMACHI'],Return:['','鶴見','TSURUMI'],Sea:['','海芝浦','UMI-SHIBAURA']},own:{pan:2}};
localShapes.B101={...old105,name:'101系 南武支線',cars:2,paint:'e3cba6',belt:[1.480,1.840,'1f8a63'],footBelt:[1.000,1.085,'1d4a38'],leafBelt:[[1.480,1.840,'1f8a63']],signs:{Board:['','浜川崎','HAMA-KAWASAKI'],Return:['','尻手','SHITTE']},
 signAt:{...old105.signAt,run:[-.835,3.205,.50,.185,'833H','seam']},own:{pan:1,scheme:[[1.480,1.840,'1f8a63'],[1.000,1.085,'1d4a38']]}};
localShapes.B205={...localShapes.Y205,frontWindows:[[-1.160,1.160,2.010,3.110]],wipers:[[[.20,1.97],[.02,2.06],[-.50,2.12],.055,true],[[1.00,1.97],[.80,2.06],[.28,2.12],.055,true]],kin:'Y205',like:'Y205',front:'f205n',name:'205系1100番台 鶴見線',markInk:'panel',cars:3,skirt:{mat:'tin',x:9.68,b:.28,t:.90,hole:.62,cut:.52},noseTint:'aeb3b9',skin:'white',guard:{},
 sash209:[[1.700,1.928,'f4bd1f'],[1.628,1.700,'f3f4f2'],[1.548,1.628,'3a90dd']],signs:{Board:['','扇町','OGIMACHI'],Return:['','鶴見','TSURUMI'],Sea:['','海芝浦','UMI-SHIBAURA']},signAt:{to:[0,3.325,.62,.18],d:.050,ink:'sorange'},
 own:{pan:2,scheme:[[1.630,1.865,'f4bd1f'],[1.595,1.630,'f3f4f2'],[1.545,1.595,'3a90dd'],[3.20,3.298,'f4bd1f']]}};
localShapes.J205={...localShapes.B205,name:'205系1000番台 南武支線',markInk:undefined,cars:2,sash209:[[1.675,1.928,'119b8a'],[1.660,1.675,'f3f4f2'],[1.548,1.660,'f4bd1f']],
 signs:{Board:['','浜川崎','HAMA-KAWASAKI'],Return:['','尻手','SHITTE']},own:{pan:1,scheme:[[1.650,1.880,'119b8a'],[1.638,1.650,'f3f4f2'],[1.545,1.638,'f4bd1f'],[3.20,3.298,'ead6ae']]}};
localShapes.B127={...localShapes.E127,kin:'A131',like:'E127',name:'E127系0番台 南武支線',cars:2,skirtTone:'7b7f89',plough:{gap:.40,b:.330,bar:.620,post:1.19,slant:.10},bands:[[1.530,1.722,'f2c230',.022,.096],[1.722,1.822,'14907a',.118,.053]],signs:{Board:['','浜川崎','HAMA-KAWASAKI'],Return:['','尻手','SHITTE']},
 own:{scheme:[[1.530,1.722,'f2c230'],[1.722,1.822,'14907a'],[3.118,3.20,'14907a'],[3.2,3.292,'f2c230']]}};
localShapes.N131={...localShapes.M131,kin:'A131',like:'M131',name:'E131系200番台',cars:3,rim:'f1f3f4',dotInks:{w:'eef7fa',c:'4cc6d2',b:'4d9be8'},dotGrid:[.130,.081,1.755],dotRows:[[.814,'w'],[.876,'ww'],[1.190,'w-bbb'],[1.264,'bbbccb'],[1.190,'cccccb']],signs:{Board:['','松本','MATSUMOTO'],Return:['','甲府','KOFU'],Nagano:['','長野','NAGANO']},
 own:{pan:2,scheme:[[1.37,1.57,'2fb9ae'],[1.57,1.725,'4c93d6'],[3.118,3.20,'2fb9ae'],[3.2,3.292,'4c93d6']]}};
localShapes.N211={...localShapes.T211,guard:{tone:'8f9499',gap:0,bar:.470,post:1.06,slant:.30,W:1.300,low:1.22,b:.245,t:.985,x:9.690},kin:'G211',like:'T211',name:'211系 長野色',cars:6,own:{pan:18,scheme:[[1.412,1.557,'62d2c2'],[1.558,1.825,'73a8dc'],[3.109,3.225,'73a8dc']]}};
const inner231={...localShapes.S231,like:'S231'};
delete inner231.passing;delete localShapes.S231.passing;delete localShapes.S2095.passing;delete localShapes.K2095.passing;for(const id of ['P209','P05','P07','P15'])delete localShapes[id].passing;
// The 207's own stripes must not show under the bands of its metro cousins.
for(const id of ['P209','P2099','P05','P50'])localShapes[id].zones=[];
localShapes.P05.guard={tone:'eef0f1',gap:0,bar:.440,post:1.02,slant:.36,W:1.330,low:1.16,knee:.48,b:.230,t:.975,x:9.735,box:true};
localShapes.P07.guard={tone:'e6e9eb',gap:0,bar:.440,post:.94,slant:.05,W:1.330,low:1.18,knee:.46,b:.230,t:.975,x:9.735,box:true};
localShapes.P07.scheme=[[1.660,1.850,'58aee2'],[1.866,1.918,'2b3f8f'],[3.12,3.20,'58aee2']];
localShapes.P05.signs={Board:['','三鷹','MITAKA'],Return:['','東葉勝田台','TOYO-KATSUTADAI'],Tsudanuma:['','津田沼','TSUDANUMA']};for(const id of ['P07','P15'])localShapes[id].signs=localShapes.P05.signs;
localShapes.P05.signAt={run:[-.83,3.335,.40,.165,'55S','snow'],to:[.68,3.335,.86,.165],d:.040,ink:'snow'};
localShapes.P07.signAt={...localShapes.P05.signAt,run:[-.89,3.335,.40,.165,'97S','snow']};
localShapes.P15.signAt={run:[-.965,3.205,.335,.175,'57S','snow'],to:[.605,3.205,.92,.175],d:.040,ink:'snow'};
localShapes.P20={...localShapes.P05,like:'P05',front:'m05n',name:'東葉高速2000系',capTint:'c9cbcc',skirt:{mat:'white',x:9.74,b:.24,t:.96,hole:.52,cut:.44},
 signs:{Board:['','東葉勝田台','TOYO-KATSUTADAI'],Return:['','三鷹','MITAKA']},signAt:{run:[-.86,3.30,.38,.17,'02T','snow'],to:[.70,3.30,.86,.17],d:.040,ink:'snow'},
 own:{scheme:[[1.560,1.700,'f08a1c'],[1.700,1.722,'f4f4f2'],[1.722,1.790,'d23f36'],[3.12,3.20,'e8593a']]}};

localShapes.S2319={...inner231,name:'E231系900番台',signs:{Board:['','三鷹','MITAKA'],Return:['','千葉','CHIBA']}};
localShapes.M231={...inner231,front:'e231_500',skin:'white',noseTint:'eef0ef',capTint:'d9dbda',name:'E231系500番台',cars:11,signs:{Board:['','山手線','YAMANOTE LINE']},signAt:{to:[.36,3.33,.80,.205],run:[-.86,3.33,.50,.17,'1605G','sorange'],d:.058,ink:'sorange'},
 own:{pan:292,crewPaint:undefined,guard:{},scheme:[[1.462,1.782,'86c232'],[3.090,3.232,'86c232']]}};
localShapes.T231={...inner231,front:'e231_800',skin:'tin',frontWindows:[[-1.20,-.50,2.04,3.14],[-.44,1.20,2.04,3.14]],name:'E231系800番台',signs:{Board:['','中野','NAKANO'],Return:['','津田沼','TSUDANUMA'],Mitaka:['','三鷹','MITAKA']},signAt:{to:[.13,3.33,.86,.19],run:[-.86,3.33,.52,.17,'01S','sorange'],d:.058,ink:'sorange'},
 own:{crewPaint:'45aede',scheme:[[1.462,1.665,'58b8e6'],[1.665,1.790,'2347a5'],[3.110,3.232,'58b8e6']]}};
localShapes.C233={...localShapes.N233,kin:'N233',like:'N233',name:'E233系0番台',signs:{Board:['快速','東京','TOKYO'],Return:['快速','高尾','TAKAO'],Local:['各停','高尾','TAKAO'],Special:['中央特快','高尾','TAKAO'],Ome:['','青梅','OME'],Okutama:['','奥多摩','OKUTAMA']},
 own:{leafBelt:undefined,corner:true,pan:146,scheme:[[1.47,1.80,'f07f1e'],[3.09,3.24,'f07f1e']]}};
localShapes.M235={...localShapes.Y235,kin:'N233',like:'Y235',name:'E235系0番台',cars:11,datum:undefined,bandStop:undefined,hoop:'78bb2c',sheet:'0c1013',leafTint:'78bb2c',idle:undefined,signs:{Board:['','山手線','YAMANOTE LINE']},signAt:{to:[0,3.336,1.30,.19],d:.036,ink:'snow'},
 own:{scheme:[]}};
localShapes.S235={...localShapes.M235,name:'E235系 中央・総武線各駅停車',cars:10,hoop:'e2a516',leafTint:'e2a516',signs:{Board:['','三鷹','MITAKA'],Return:['','千葉','CHIBA']},own:{pan:146,scheme:[]}};
localShapes.C257={...localShapes.E257T,kin:'N233',like:'E257T',azusa:true,name:'E257系0番台',zones:[[1.0,3.25,'f0b71c','azusa']],leafZones:null,own:{}};
localShapes.C353={...localShapes.P259,prow:true,wipers:undefined,dome:false,passing:undefined,front:'e353',name:'E353系',cars:9,pan:0,windows:6,split:.10,sash:[1.93,2.72],
 datum:{half:1.46,doors:[-8.90,6.38],midDoors:[-8.95,8.95],cab:2},noseFrom:7.88,join:7.90,crew:7.38,crewWin:[.155,1.98,2.76],roof:3.60,paint:'f3f4f9',noseTint:'f3f4f9',
 solo:{lead:[4.20,-6.95,6],mid:[6.95,-6.95,7],post:.045,mull:false},hexBand:{lead:[-7.38,4.63],mid:[-7.38,7.38],b:1.855,t:2.795,tip:.37},beacons:[],roofTint:'54565c',
 zones:[[3.065,3.30,'4b50ba']],cabHalf:1.10,frontWindows:[[-.60,.60,3.295,3.745]],capTint:'3a3d44',sideName:'E353',
 sideSign:{x:-6.55,midX:-7.7,w:.62,b:2.90,t:3.015,style:'express'},own:{pan:292}};
// 29 December 2026: Odakyu, Chiyoda and Joban sets driven by the player. The
// cabs are those of the neighbours in odawara.js, bodies follow the same sides.
const odaStock=(fam,o)=>{const f=odawaraFamilies[fam],X={
  Odakyu:[.985,9.655,1.176,9.723,1.506,9.764,1.795,9.748,1.848,9.636,2.10,9.597,3.21,9.490,3.391,9.475,3.502,9.446,3.60,9.370,3.645,9.280],
  Chiyoda:[1.012,9.634,1.277,9.72,1.641,9.753,1.871,9.762,2.184,9.751,3.188,9.689,3.408,9.672,3.543,9.631,3.626,9.544,3.651,9.468],
  Joban:[.969,9.715,1.156,9.735,1.463,9.758,1.95,9.761,2.17,9.757,3.05,9.690,3.28,9.647,3.46,9.585,3.57,9.500,3.635,9.330]}[fam];
 const jr=fam==='Joban',ch=fam==='Chiyoda',l=jr?-1.179:ch?-1.042:-1.146,r=jr?-.503:ch?-.34:-.48;
 return {...localShapes.W207,windowBand:undefined,layout:'bench',passage:false,cars:10,flare:0,lean:0,zones:undefined,base:f.base,join:f.join,crew:f.crew,crewHalf:.265,crewWin:[.165,1.98,2.92],roof:f.roof,
  oda:fam,front:'oda',windows:2,split:.16,sash:[1.95,2.92],noCabBay:true,datum:{half:f.half,doors:f.doors,midDoors:[-7.2,-2.4,2.4,7.2],cab:2},
  profile:{knots:X,curve:jr?.118:ch?.248:.157,rad:ch?.133:.121,cap:.10},frontWindows:[[-1.267,l-.064,1.994,3.144],[l+.042,r-.042,1.994,3.144],[r+.074,1.253,1.994,3.144]],
  signAt:{to:[.342,3.314,1.149,.199],d:.106,ink:'snow'},flushGlass:true,railGuard:true,capTint:jr?'c9cbca':'c4c7c9',sideSign:{bay:2,midBay:2,w:.86,b:3.06,t:3.26},...o}};
localShapes.O400=odaStock('Odakyu',{signAt:{to:[.342,3.290,1.149,.175],d:.050,ink:'snow'},name:'小田急4000形',frontWindows:odakyuWindows,pan:82,body:'roof',steelTint:'dfe2e4',scheme:[[1.437,1.809,'1f7fcd']],leafBelt:[[1.437,1.809,'1f7fcd']],ac:[[0,4.24]],midAc:[[0,4.24]],
 signs:{Board:['急行','小田原','ODAWARA'],Return:['急行','新宿','SHINJUKU'],Local:['各停','小田原','ODAWARA'],ExpressFujisawa:['急行','藤沢','FUJISAWA'],ExpressSagami:['急行','相模大野','SAGAMI-ONO'],RapidSagami:['快速急行','相模大野','SAGAMI-ONO'],Rapid:['快速急行','小田原','ODAWARA'],RapidUp:['快速急行','新宿','SHINJUKU'],LocalUp:['各停','新宿','SHINJUKU'],
  Fujisawa:['各停','藤沢','FUJISAWA'],Enoshima:['各停','片瀬江ノ島','KATASE-ENOSHIMA'],Karakida:['各停','唐木田','KARAKIDA'],Yurigaoka:['各停','新百合ヶ丘','SHIN-YURIGAOKA'],Sagami:['各停','相模大野','SAGAMI-ONO'],RapidFujisawa:['快速急行','藤沢','FUJISAWA'],
  Toride:['各駅停車','取手','TORIDE'],Uehara:['各駅停車','代々木上原','YOYOGI-UEHARA']}});
localShapes.C160=odaStock('Chiyoda',{name:'東京メトロ16000系',pan:162,body:'aluminium',glassTint:'284356',capTint:'858a90',
 profile:{knots:[1.012,9.640,1.09,9.685,1.138,9.701,1.215,9.68,1.440,9.803,1.760,9.816,2.166,9.771,2.652,9.599,3.209,9.341,3.36,9.263,3.5,9.142,3.608,9.026,3.651,8.937],curve:.29,rad:.236,cap:.18},
 frontWindows:[[-1.178,-.741,2.139,3.006],[-.618,-.051,1.995,3.303],[.075,1.174,2.109,3.006]],
 signAt:{to:[.619,3.157,1.027,.208],d:.086,ink:'snow'},
 scheme:[[1.521,1.749,'00996f'],[1.749,1.821,'aaca34'],[3.184,3.222,'aaca34'],[3.222,3.327,'00996f']],leafBelt:[[1.521,1.749,'00996f'],[1.749,1.821,'aaca34']],ac:[[-1.7,3.456],[3.464,3.456]],midAc:[[-2.6,3.456],[2.6,3.456]],
 signs:{Board:['各駅停車','代々木上原','YOYOGI-UEHARA'],Return:['各駅停車','取手','TORIDE'],Abiko:['各駅停車','我孫子','ABIKO']}});
localShapes.J233=odaStock('Joban',{name:'E233系2000番台',pan:146,body:'roof',steelTint:'eaeae8',scheme:[[1.398,1.809,'22998c'],[3.161,3.303,'22998c']],leafBelt:[[1.398,1.809,'22998c']],mullions:[.38],ac:[[0,4.31]],midAc:[[0,4.31]],
 signs:{Board:['各駅停車','代々木上原','YOYOGI-UEHARA'],Return:['各駅停車','取手','TORIDE'],Abiko:['各駅停車','我孫子','ABIKO']}});
localShapes.J231={...localShapes.S231,like:'S231',name:'E231系0番台 常磐線快速',signs:{Board:['快速','取手','TORIDE'],Return:['快速','上野','UENO'],Shinagawa:['快速','品川','SHINAGAWA']},signAt:{to:[.20,3.33,.80,.205],run:[-.80,3.33,.48,.17,'1351H','sorange'],d:.058,ink:'sorange'},
 canary:'16a58c',lime:'8fcf4a',own:{crewPaint:'16a58c',scheme:[[1.462,1.700,'16a58c'],[1.700,1.782,'8fcf4a'],[3.090,3.232,'16a58c']]}};
// Izu sets of the former Boso class: gangway cabs at both ends, five cars.
localShapes.E257U={...localShapes.P257,izu:true,guard:{tone:'e6e8e9'},passing:undefined,name:'E257系2500番台',paint:'f4f5f5',noseTint:'f4f5f5',leafTint:undefined,capTint:'23272e',zones:localShapes.E257T.zones,leafZones:localShapes.E257T.leafZones,
 roofTint:'eef0ef',skirt:{mat:'white',x:9.71,b:.25,t:.98,hole:.52,cut:.52}};
// 251 series: high floor, windows that climb into the roof, two decks at the ends.
localShapes.V251={...expressBase,front:'x251',name:'251系 スーパービュー踊り子',cars:10,pan:292,windows:7,decks:true,split:.10,sash:[2.36,3.34],
 solo:{lead:[3.50,-5.90,5],mid:[7.45,-7.45,8],post:.055,mull:false,extra:{lead:[[-7.05,-6.35,1.98,3.34],[2.50,2.84,1.19,1.84],[.25,2.17,1.19,1.84],[-1.80,.12,1.19,1.84],[-3.85,-1.93,1.19,1.84],[-5.86,-3.98,1.19,1.84]]}},
 gate:.520,leafHalf:.510,leafPane:.200,leafSill:1.90,datum:{half:1.475,doors:[-8.45],midDoors:[-8.75],cab:2},flushGlass:true,glassTint:'2a3646',noWindowStickers:true,
 paint:'eef1f1',noseTint:'eef1f1',flare:0,lean:0,base:.98,join:7.05,crew:6.20,crewHalf:.29,crewBase:1.15,crewTop:3.02,crewWin:[.17,2.05,2.86],roof:3.80,
 profile:{knots:[.98,9.83,1.10,9.93,1.35,9.985,1.62,9.96,1.84,9.86,2.05,9.77,2.40,9.58,2.80,9.28,3.10,8.98,3.35,8.59,3.55,8.11,3.70,7.57,3.80,7.10],curve:.39,rad:.44,cap:.24},
 frontWindows:[[-1.199,1.199,2.015,3.088]],zones:[[0,1.80,'23968f'],[1.80,1.86,'5863a3'],[2.29,3.40,'2d3548','panes']],leafZones:[[0,1.80,'23968f'],[1.80,1.86,'5863a3']],
 ac:[],midAc:[],roofTint:'8d8480',crewNoRails:true,smoothRoof:true,roofBeads:[],yawDamper:true,truckType:'beam',skirt:{mat:'white',x:9.80,b:.24,t:.98,hole:.50,cut:.50,tint:'23968f'},capTint:'d5d9da',
 sideSign:{x:-7.49,midX:-7.95,w:.66,b:2.95,t:3.10,style:'express'},beacons:[{x:3.6,h:.20}],wipers:[],
 hiDetail:{wipers:true,glass:true,lamps:true,side:{sill:true,beads:false,prioritySeat:false},roof:true,under:true}};
// Classes that carry their name on the nose and need no separate blind.
// Keep the original 0-series profile. On the 2000 the black cab
// has a wider shoulder and a continuous curved transition to the roof.
localShapes.E257T={...localShapes.E257T,
 glassTint:'395468',frontWindows:[[-1.252,1.252,2.465,3.181]],
 profile:{knots:[.98,9.744,1.03,9.781,1.14,9.822,1.37,9.850,1.7,9.873,2.16,9.813,2.41,9.758,2.66,9.698,2.89,9.652,3.26,9.560,3.49,9.431,3.56,9.345],curve:.180,rad:.235,cap:.17},
 wipers:[[[-.52,2.416],[-.69,2.516],[-1.035,2.539],.088,true],[[.74,2.416],[.53,2.542],[.094,2.572],.088,true]]};
// Approximate equipment centres in metres, not measured diagrams.
// Keep the low saloon of the observation car clear between the trucks.
localShapes.V251.undergear={
 lead:[[-4.66,.80,'box'],[-3.58,.94,'batt'],[3.41,1.26,'tank'],[4.62,.79,'valve']],
 motor:[[-4.06,1.71,'grid'],[-2.42,1.25,'box'],[-.65,1.97,'cam'],[1.3,1.62,'grid'],[2.98,1.31,'fan'],[4.51,.98,'valve']],
 trailer:[[-4.22,1.38,'tank'],[-2.58,1.48,'comp'],[-.94,1.32,'box'],[1.23,1.60,'batt'],[3.09,1.28,'tank'],[4.55,.78,'valve']]};
localShapes.C160.undergear={
 lead:[[-4.29,1.11,'batt'],[-2.69,1.54,'box'],[-1.35,.82,'valve'],[.06,1.68,'comp'],[1.91,1.52,'tank'],[3.86,1.61,'box']],
 motor:[[-4.33,1.03,'box'],[-2.47,2.29,'inverter'],[-.42,1.39,'reactor'],[1.05,1.04,'box'],[2.61,1.63,'inverter'],[4.30,1.10,'valve']],
 trailer:[[-4.13,1.46,'box'],[-2.09,1.95,'aux'],[-.27,1.08,'batt'],[1.46,1.61,'tank'],[3.76,1.81,'comp']]};
localShapes.E257T.undergear={...localShapes.E257T.undergear,
 lead:[[-4.14,1.43,'tank'],[-2.56,1.29,'comp'],[-1.18,.91,'valve'],[.29,1.65,'box'],[2.43,2.02,'aux'],[4.29,1.18,'batt']]};
const quietNose=id=>['E257U','E185','E257T','C257','C353','E215','Y217','Y235','P05','P07','P15','P20','P50','PKQ','P257','P259'].includes(id)||(localShapes[id].front||'')[0]==='x';
const leadLeaf=id=>id==='E257T'||['V251','E257U','P257','C257','C353','P259','C85','C383','H7000','W285'].includes(id);
// Sets that run coupled on the parallel tracks: dark lamps at the joint.
for(const id of ['K231','C373','W285','E257T','E257U'])localShapes[id].coupled=true;
// Real stainless cars look like dull grey sheet, not chrome, and brake dust
// turns everything below the floor a warm grey.
for(const [id,tint] of Object.entries({T231:'dadada',S2319:'dadada',S231:'dadada',S2095:'dadada',K2095:'dadada',M231:'dddddc',N211:'d6d6d4',M205:'e2e2e0',B205:'e2e2e0',J205:'e2e2e0',B127:'dcdcda',
 C233:'eaeae8',M235:'eaeae8',S235:'eaeae8',P05:'f2f3f3',P07:'f2f3f3',P15:'eceded',P20:'e4e5e5',J231:'dadada'}))Object.assign(localShapes[id],{body:'roof',steelTint:tint});
for(const id of ['B103','B101','B205','J205','B127','N131','N211','C201','M205','C233','M231','M235','T231','S2319','S231','S235','P05','P07','P15','P20','S2095','K2095','J231','J233','O400','C160'])
 Object.assign(localShapes[id],{bogieTint:'7a736a',gearTint:'857e74'});

// Cab cars of the JNR four door family keep the even door pitch of 4.87 m: the
// crew door stands right behind the nose, with no window between them.
// Measured on side views of KuHa 205-1102, KuHa 201-139, E233-37 and E235-1.
for(const id of ['M205','B103','B101','B205','J205'])Object.assign(localShapes[id],{crew:8.96,quarter:undefined,ac:[[-.10,3.70]],midAc:[[0,3.70]],noCabBay:true});
Object.assign(localShapes.C201,{crew:9.02,sideJR:8.51,ac:[[-.39,3.70]],midAc:[[0,3.70]],noCabBay:true});
// KuHa 201-66 (RailFile): upright to the eaves with corners of only some 7 cm.
Object.assign(localShapes.C201,{join:9.69,profile:{knots:[.996,9.79,1.078,9.810,1.38,9.812,1.986,9.813,2.301,9.814,3.253,9.810,3.427,9.808,3.51,9.807,3.57,9.804,3.61,9.795,3.636,9.765,3.649,9.720],curve:.030,rad:.080,cap:.158}});
// One two-light window 2.05 m wide between the doors, black mark behind the first door (KuHa 205-1102).
for(const id of ['M205','B205','J205'])Object.assign(localShapes[id],{dropSash:true,paneWidth:2.05,paneLights:2,sideJR:6.13,sideInk:'gunmetal'});
// KuHa 210-3042: four separate lights between doors, a single one behind the crew door.
// KuHa 210 of Shizuoka (RailFile.jp): the side stripes are thinner and higher than those round the white front.
Object.assign(localShapes.G211,{sideScheme:[[1.560,1.655,'197856'],[1.655,1.870,'f47a22']],cabLight:[.38,.90],hiBandStop:9.43});
Object.assign(localShapes.N211,{pillars:[[.33,.82],[1.21,2.32]],cabLight:[.34,.83],ac:[[0,3.62]],midAc:[[0,3.62]]});
Object.assign(localShapes.C233,{ac:[[-.81,4.09]],midAc:[[0,4.09]]});
for(const id of ['M235','S235'])Object.assign(localShapes[id],{doorHead:[.62,3.32],own:{...localShapes[id].own,mullions:[.36],mullionHalf:.034},crew:8.10,ac:[[-.81,4.10]],midAc:[[0,4.10]]});
// One wide roof unit in the middle of the Tozai Line cars, not two.
// The same window corrections on the two older classes, nothing else about them.
Object.assign(localShapes.Y205,{dropSash:true,paneWidth:2.05,paneLights:2});
localShapes.Y235.own={...localShapes.Y235.own,mullions:[.36],mullionHalf:.034};
localShapes.P05.windows=1; // sixth batch: one wide pane
// 07-106: uneven door pitch, one pane of 1.5 m in the outer bays and 1.95 m in the middle.
Object.assign(localShapes.P07,{windows:1,paneWidth:1.52,paneMid:1.95,crew:8.52});
// KuHa E126-12: no window ahead of the crew door.
Object.assign(localShapes.B127,{quarter:undefined,ac:[[-.20,3.30]],midAc:[[-.20,3.30]]});
// KuMoHa E127-12 (RailFile): an upright front whose corners return only .16 m, the crew
// door .95 m behind the tip. Both colours of the class share the body.
for(const id of ['E127','B127'])Object.assign(localShapes[id],{join:9.63,crew:8.845,hiBandStop:9.62,
 profile:{knots:[.973,9.735,1.042,9.765,1.231,9.785,1.398,9.793,1.794,9.795,2.07,9.795,3.129,9.785,3.42,9.778,3.53,9.768,3.60,9.745,3.635,9.700,3.649,9.640],curve:.050,rad:.100,cap:.16}});
// Its belts cross the crew door and the leaves and reach the corner, as on the same view.
Object.assign(localShapes.B127,{bandFront:'door',leafBelt:[[1.530,1.722,'f2c230'],[1.722,1.822,'14907a']]});
for(const id of ['N211','T211','G211'])localShapes[id].hiBandStop=9.44; // KuHa 211-2022 and KuMoHa 211-5613, whose upper belt is orange alone
// KuHa 205-1102 (RailFile): flat to the roof, corners .2 m deep, crew door 1.0 m back.
for(const id of ['B205','J205'])Object.assign(localShapes[id],{join:9.61,crew:8.80,hiBandStop:9.51,
 profile:{knots:[.996,9.78,1.078,9.807,1.38,9.812,1.986,9.813,2.301,9.814,3.253,9.806,3.427,9.804,3.51,9.803,3.565,9.798,3.61,9.778,3.636,9.735,3.649,9.670],curve:.041,rad:.129,cap:.158}});
for(const id of ['P05','P07','P15','P20'])Object.assign(localShapes[id],{ac:[[0,5.25]],midAc:[[0,5.25]]});

// Guests of the Toyoko Line. Their fronts are in fukutoshin.js.
const guestStock={...metroStock,signs:undefined,cars:10,pan:146,windows:1,paneWidth:1.95,zones:[],flare:0,lean:0,crewHalf:.265,crewWin:[.165,1.98,2.92],sash:[1.93,2.92],railGuard:true,flushGlass:true,noCabBay:true,
 yawDamper:false,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true},bogieTint:'7a736a',gearTint:'857e74',ac:[[0,4.3]],midAc:[[0,4.3]],sideSign:{bay:2,midBay:2,w:.80,b:3.05,t:3.24},datum:{half:1.4,doors:[-7.60,-2.80,2.00,6.80],midDoors:[-7.2,-2.4,2.4,7.2],cab:2}};
delete guestStock.passing;
const guestSigns=()=>({Board:['各停','元町・中華街','MOTOMACHI-CHUKAGAI'],Return:['各停','渋谷','SHIBUYA'],Express:['急行','元町・中華街','MOTOMACHI-CHUKAGAI'],ExpressUp:['急行','渋谷','SHIBUYA'],Motomachi:['特急','元町・中華街','MOTOMACHI-CHUKAGAI'],Shibuya:['特急','渋谷','SHIBUYA']});
const guestKinds={各停:'2b6fc0',急行:'d8322b',特急:'e07a1a'};
Object.assign(localShapes,{
 M100:{...guestStock,name:'東京メトロ10000系',front:'m100',body:'aluminium',skin:'white',noseTint:'b9bcbe',capTint:'2c2927',signs:guestSigns(),
  scheme:[[1.485,1.575,'f1f1ee'],[1.575,1.615,'dcae2a'],[1.615,1.775,'a4532c'],[3.095,3.190,'f1f1ee'],[3.190,3.228,'dcae2a'],[3.228,3.303,'a4532c']],leafBelt:[[1.485,1.575,'f1f1ee'],[1.575,1.615,'dcae2a'],[1.615,1.775,'a4532c']],
  profile:{knots:[1.0,9.70,1.06,9.745,1.40,9.775,1.90,9.765,2.4,9.690,3.0,9.560,3.3,9.480,3.45,9.420,3.55,9.34,3.61,9.24,3.65,9.09],curve:.150,rad:.17,cap:.20},
  frontWindows:[[-1.255,-.425,2.140,3.100],[-.325,.325,2.140,3.330],[.425,1.255,2.140,3.100]],wipers:[[[.85,1.840],[.985,2.08],[1.185,2.50],.080,true]],
  guard:{tone:'d9dcde',gap:0,bar:.400,post:1.18,slant:.42,W:1.345,low:1.13,knee:.46,b:.200,t:.985,x:9.740,box:true},
  signAt:{run:[-1.055,3.320,.34,.190,'89S','snow'],kind:[-.665,3.320,.36,.190],to:[.830,3.320,.78,.200],tint:guestKinds,d:.044,ink:'snow'}},
 M170:{...guestStock,name:'東京メトロ17000系',cars:8,pan:0x24,front:'m170',body:'aluminium',skin:'white',noseTint:'b9bcbe',capTint:'2e3138',capEdge:[1.245,'e2652c'],signs:guestSigns(),triple:true,
  scheme:[[1.560,1.655,'e9d22a'],[1.655,1.765,'e2652c'],[3.110,3.190,'e9d22a'],[3.190,3.303,'e2652c']],leafBelt:[[1.560,1.655,'e9d22a'],[1.655,1.765,'e2652c']],
  profile:{knots:[1.0,9.735,1.06,9.775,1.40,9.815,1.80,9.805,2.3,9.715,2.9,9.560,3.2,9.465,3.42,9.370,3.54,9.28,3.61,9.17,3.65,9.02],curve:.165,rad:.27,cap:.19},
  frontWindows:[[-1.150,-.745,2.250,3.330],[-.610,-.030,2.190,3.330],[.110,1.150,2.190,3.330]],wipers:[[[.72,1.925],[.56,2.10],[.20,2.60],.080,true]],
  guard:{tone:'c9cccf',gap:0,bar:.470,post:.745,slant:.18,W:1.350,low:1.12,knee:.60,b:.220,t:.985,x:9.760},
  signAt:{run:[-.945,3.215,.34,.175,'15S','snow'],kind:[.315,3.215,.30,.180],to:[.800,3.215,.66,.180],tint:guestKinds,d:.050,ink:'snow'}},
 S600:{...guestStock,name:'西武6000系50番台',front:'s600',body:'aluminium',skin:'white',noseTint:'f0f1ee',capTint:'e6e7e4',signs:guestSigns(),
  scheme:[[1.525,1.735,'1f48a8'],[1.752,1.800,'1f48a8'],[3.150,3.235,'1f48a8']],leafBelt:[[1.525,1.735,'1f48a8'],[1.752,1.800,'1f48a8']],
  profile:{knots:[1.0,9.720,1.06,9.755,1.40,9.775,1.90,9.770,2.4,9.735,3.0,9.665,3.3,9.625,3.45,9.590,3.55,9.53,3.61,9.44,3.65,9.29],curve:.075,rad:.15,cap:.18},
  frontWindows:[[-1.115,-.630,2.240,2.955],[-.375,1.200,2.190,3.105]],wipers:[[[.250,1.945],[.120,2.14],[-.100,2.49],.060,true],[[.880,1.960],[.735,2.15],[.500,2.49],.060,true]],
  guard:{tone:'75808e',gap:0,bar:.475,post:.645,slant:.02,W:1.320,low:1.15,knee:.60,b:.200,t:.985,x:9.700,step:[.740,1.045]},
  signAt:{kind:[-.140,3.300,.42,.205],to:[.610,3.300,.98,.215],run:[-.870,3.345,.42,.150,'32M','snow'],tint:guestKinds,d:.044,ink:'snow'}},
 S400:{...guestStock,name:'西武40000系50番台',front:'s400',body:'aluminium',skin:'aluminium',capTint:'1d2024',capEdge:[1.170,'b4b7ba'],signs:guestSigns(),scheme:[],zones:[[1.16,3.02,'2a9fdc','jambs']],leafZones:[],
  profile:{knots:[1.0,9.700,1.06,9.745,1.40,9.790,1.90,9.785,2.4,9.725,3.0,9.600,3.3,9.505,3.45,9.430,3.55,9.35,3.61,9.25,3.65,9.09],curve:.165,rad:.24,cap:.19},
  frontWindows:[[-1.180,-.690,2.105,3.120],[-.585,.025,2.025,3.120],[.125,1.180,2.025,3.120]],wipers:[[[.660,1.725],[.460,1.96],[.185,2.29],.070,true],[[-.110,1.645],[-.090,1.95],[-.035,2.50],.070,false],[[1.040,1.805],[1.120,2.02],[1.170,2.66],.070,false]],
  guard:{tone:'c4c7ca',gap:0,bar:.510,post:.930,slant:.32,W:1.340,low:1.20,knee:.40,b:.190,t:.710,x:9.740,noJumpers:true},
  signAt:{kind:[-.400,3.315,.36,.190],to:[.165,3.315,.72,.200],tint:guestKinds,d:.044,ink:'snow'}},
 T507:{...guestStock,name:'東武50070型',front:'t507',body:'aluminium',skin:'tin',capTint:'c3c6c8',signs:guestSigns(),scheme:[],zones:[[1.93,2.92,'f07d14','besides']],leafZones:[],
  profile:{knots:[1.0,9.725,1.06,9.755,1.40,9.775,1.90,9.770,2.4,9.740,3.0,9.665,3.3,9.610,3.45,9.565,3.55,9.49,3.61,9.38,3.65,9.22],curve:.080,rad:.16,cap:.18},
  frontWindows:[[-1.250,-.700,2.150,3.480],[-.545,1.250,2.150,3.120]],wipers:[[[.46,1.990],[.05,2.09],[-.46,2.12],.060,true],[[1.06,2.020],[.62,2.11],[.13,2.13],.060,true]],
  guard:{tone:'777d82',gap:0,bar:.385,post:1.17,slant:.01,W:1.200,low:1.170,knee:.30,b:.190,t:.400,x:9.700,noJumpers:true},
  signAt:{kind:[-.185,3.300,.34,.180],to:[.355,3.300,.68,.190],run:[.965,3.300,.34,.170,'03T','jade'],tint:guestKinds,d:.046,ink:'snow'}},
 T900:{...guestStock,name:'東武9000型',front:'t900',body:'bright',skin:'satin',capTint:'cfd2d3',signs:guestSigns(),
  scheme:[[1.560,1.745,'a5182f']],leafBelt:[[1.560,1.745,'a5182f']],
  profile:{knots:[1.0,9.735,1.06,9.755,1.40,9.765,1.90,9.765,2.4,9.750,3.0,9.710,3.3,9.685,3.45,9.655,3.55,9.60,3.61,9.51,3.65,9.37],curve:.060,rad:.13,cap:.19},
  frontWindows:[[-1.185,-.845,2.190,3.080],[-.625,-.155,2.250,2.850],[.150,1.185,2.190,3.080]],wipers:[[[.56,2.078],[.84,2.150],[1.19,2.165],.060,true]],
  guard:{tone:'777d82',gap:0,bar:.320,post:1.17,slant:.01,W:1.200,low:1.140,knee:.28,b:.175,t:.335,x:9.700,noJumpers:true},
  signAt:{kind:[.480,3.270,.34,.185],to:[.915,3.270,.50,.190],run:[-1.035,3.270,.36,.165,'82T','snow'],tint:guestKinds,d:.040,ink:'snow'}}
});
// The ten car sets of the 17000 class. Numbers and length differ, the pantographs are placed as on the 10000 class.
localShapes.M17T={...localShapes.M170,cars:10,pan:146,signs:guestSigns()};

// KeYo 501 fixed formation. Collectors on cars 3, 5 and 9; cars 5 and 9
// use a folded spare variant, car 9 only on the split set.
localShapes.KE5={...localShapes.N233,kin:'N233',like:'N233',name:'E233系5000番台',pan:276,spareCars:true,coupled:true,
 signs:{Katsuura:['快速','勝浦','KATSUURA'],Naruto:['快速','成東','NARUTO'],Tokyo:['快速','東京','TOKYO']},
 own:{scheme:[[1.47,1.80,'c72845'],[3.09,3.24,'c72845']],leafBelt:[[1.47,1.80,'c72845']]}};
for(const [name,item] of Object.entries(localShapes)){
 const id=item.like||name; // a repainted sister takes the same fittings
 if(id==='U223')Object.assign(item,{lean:0,flare:.075,flareZ:1.50,roof:3.64,base:1.01,crew:8.50,crewHalf:.25,sash:[1.90,2.93],ac:[[-3.4,3.5],[3.4,3.5]],midAc:[[-3.4,3.5],[3.4,3.5]],acStyle:'wau705',pantograph:{x:-6.7,style:'cross'},
 beacons:[{x:8.1,r:.046,h:.22},{x:7.9,y:.7,style:'flare'}],truckType:'cone',yawDamper:true,gearTint:'494948',noCabBay:true,
 sideSign:{bay:1,w:1.25,b:3.15,t:3.30,split:{kindW:.45,ledW:.72,gap:.08,kindColor:'254884'}},
 hiDetail:{wipers:true,lamps:true,glass:true,door:true,skirt:true,coupler:true,side:{beads:false,sill:true,prioritySeat:false},roof:true,under:true}});
 if(id==='S231')Object.assign(item,{roof:3.655,base:1.00,flare:.078,flareZ:1.50,lean:0,datum:{half:1.475,doors:[-7.41,-2.47,2.47,6.92],midDoors:[-7.41,-2.47,2.47,7.41],cab:2},quarter:null,crew:8.82,crewHalf:.265,crewBase:1.13,crewTop:3.02,crewWin:[.175,1.98,2.91],crewPaint:'eec814',crewKick:{h:.16,mat:'tin'},crewBandSkip:true,hiBandStop:9.24,sash:[1.93,2.90],mullions:[.38],eastWidth:[.74,1.65,2.02],leafHead:2.84,
 wipers:{sym:[[.90,2.02],[.68,2.10],[.37,2.23]]},guard:{bar:.48,post:.81,box:false},beacons:[{x:8.7,y:-.55,r:.052,h:.22},{x:8.7,y:.52,r:.028,h:.22}],yawDamper:false,railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(['N233','Y233','K233','S233','H233'].includes(id))Object.assign(item,{east233Detail:true,roof:3.655,base:1.00,flare:.078,flareZ:1.50,lean:0,join:9.32,crew:8.08,crewHalf:.265,crewBase:1.13,crewTop:3.02,crewWin:[.175,1.98,2.91],crewBandSkip:true,
 quarter:[8.60,9.275,2.51,3.05],quarterSplit:.5,hiBandStop:9.295,sash:[1.93,2.90],mullions:[.38],eastWidth:[.74,.68,2.02],leafHead:2.84,
 yawDamper:false,railGuard:true,glassTint:'122a1e',flushGlass:true,sideSign:{bay:2,midBay:2,w:.72,b:3.10,t:3.25,lamps:true},
 beacons:[{x:8.93,y:-.66,r:.026,h:.26},{x:8.93,y:.65,r:.052,h:.23},{x:8.22,y:.32,r:.052,h:.23}],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='Y233')Object.assign(item,{pan:68,scheme:[[1.47,1.58,'0d7e52'],[1.58,1.80,'91b83e'],[3.09,3.14,'0d7e52'],[3.14,3.25,'91b83e']]});
 if(id==='N233')Object.assign(item,{scheme:[[1.47,1.80,'009ad4'],[3.09,3.24,'009ad4']],leafBelt:[[1.47,1.80,'009ad4']]});
 if(id==='K233')Object.assign(item,{crewBandSkip:false,flare:0,lean:0,scheme:[[1.47,1.69,'1f9a5c'],[1.69,1.80,'ee7f2a'],[3.09,3.25,'1f9a5c']]});
 if(id==='S233')Object.assign(item,{flare:0,lean:0,scheme:[[1.47,1.80,'00a48c'],[3.09,3.25,'00a48c']],sideSign:{bay:2,midBay:2,w:.72,b:3.08,t:3.27,lamps:true}});
 if(id==='H233')Object.assign(item,{flare:0,lean:0,scheme:[[1.47,1.715,'8acbee'],[1.715,1.80,'f3e236'],[3.085,3.16,'f3e236'],[3.16,3.25,'8acbee']]});
 if(id==='P2092')Object.assign(item,{flare:0,lean:0,signAt:{...item.signAt,to:[0,3.335,.58,.165]},zones:[],ac:[[0,5.1]],midAc:[[0,5.1]],acStyle:undefined,sideSign:{bay:2,w:.72,b:3.10,t:3.26},skirt:{...item.skirt,mat:'white',hole:.77},mullions:[.5],scheme:[[1.465,1.57,'487cce'],[1.57,1.785,'e9b93a'],[3.10,3.22,'e9b93a'],[3.22,3.28,'487cce']],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='S2095')Object.assign(item,{flare:0,lean:0,signAt:{...item.signAt,to:[0,3.335,.65,.19]},datum:{half:1.475,doors:[-7.41,-2.47,2.47,6.92],midDoors:[-7.41,-2.47,2.47,7.41],cab:2},quarter:null,crew:8.82,crewHalf:.265,crewBase:1.13,crewTop:3.02,crewWin:[.175,1.98,2.91],crewBandSkip:true,hiBandStop:9.24,sash:[1.93,2.90],mullions:[.5],eastWidth:[.74,1.65,2.02],leafHead:2.84,guard:{bar:.48,post:.81,box:false},railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='K2095')Object.assign(item,{flare:0,lean:0,signAt:{...item.signAt,to:[0,3.335,.65,.19]},datum:{half:1.475,doors:[-7.41,-2.47,2.47,6.92],midDoors:[-7.41,-2.47,2.47,7.41],cab:2},quarter:null,crew:8.82,crewHalf:.265,crewBase:1.13,crewTop:3.02,crewWin:[.175,1.98,2.91],crewBandSkip:true,hiBandStop:9.24,sash:[1.93,2.90],mullions:[.5],eastWidth:[.74,1.65,2.02],leafHead:2.84,guard:{bar:.48,post:.81,box:false},railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='Y217')Object.assign(item,{flare:0,lean:0,crewBandSkip:true,quarterSplit:.5,mullions:[.2,.8],sash:[1.93,2.90],sideSign:{bay:2,midBay:2,w:.72,b:3.07,t:3.29,lamps:true},railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='Y235')Object.assign(item,{flare:0,lean:0,crewBandSkip:true,mullions:[],sash:[1.93,2.90],sideSign:{bay:2,midBay:2,w:.8,b:3.08,t:3.28,lamps:true},glassTint:'12382f',flushGlass:true,railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='Y205')Object.assign(item,{flare:0,lean:0,crewBandSkip:true,railGuard:true,sideSign:{bay:1,midBay:1,w:.64,b:3.13,t:3.32},sash:[1.94,2.95],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='A131')Object.assign(item,{...e131Cab,flare:0,lean:0,crewBandSkip:true,crewHalf:.265,crewWin:[.17,2.17,2.94],sash:[1.97,2.97],sideSign:{bay:2,midBay:2,w:.72,b:3.10,t:3.29,lamps:true},railGuard:true,glassTint:'123530',flushGlass:true,wide131:true,eastWidth:[.72,.69,2.02],mullions:[.36],scheme:[[1.47,1.725,'1e98b6'],[1.725,1.855,'e4c22c'],[3.118,3.205,'e4c22c'],[3.205,3.292,'1e98b6']],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:{pipes:false},side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='M131')Object.assign(item,{...e131Cab,flare:0,lean:0,crewBandSkip:true,crewHalf:.265,crewWin:[.17,2.17,2.94],sash:[1.97,2.97],sideSign:{bay:2,midBay:2,w:.72,b:3.10,t:3.29,lamps:true},railGuard:true,glassTint:'123530',flushGlass:true,wide131:true,eastWidth:[.72,.69,2.02],mullions:[.36],scheme:[[1.47,1.725,'3787bf'],[1.725,1.855,'78d7ef'],[3.118,3.205,'78d7ef'],[3.205,3.292,'3787bf']],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:{pipes:false},side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(name==='N131')Object.assign(item,{...e131Cab,flare:0,lean:0,crewBandSkip:true,crewHalf:.265,crewWin:[.17,2.17,2.94],sash:[1.97,2.97],sideSign:{bay:2,midBay:2,w:.72,b:3.10,t:3.29,lamps:true},railGuard:true,glassTint:'123530',flushGlass:true,wide131:true,eastWidth:[.72,.69,2.02],mullions:[.36],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:{pipes:false},side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='B131')Object.assign(item,{...e131Cab,flare:0,lean:0,crewBandSkip:true,crewHalf:.265,crewWin:[.17,2.17,2.94],sash:[1.97,2.97],sideSign:{bay:2,midBay:2,w:.72,b:3.10,t:3.29,lamps:true},railGuard:true,glassTint:'123530',flushGlass:true,wide131:true,eastWidth:[.72,.69,2.02],mullions:[.36],scheme:[[1.465,1.72,'d8a51f'],[1.72,1.855,'1580bf'],[3.118,3.205,'1580bf'],[3.205,3.292,'d8a51f']],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:{pipes:false},side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='E127')Object.assign(item,{flare:0,lean:0,railGuard:true,mullions:[.33,.67],sash:[1.90,2.93],glassTint:'183329',flushGlass:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='G313')Object.assign(item,{flare:0,lean:0,sash:[1.987,2.961],crewHalf:.25,crewWin:[.157,2.035,2.898],railGuard:true,sideSign:{bay:1,midBay:1,w:.72,b:3.085,t:3.275},glassTint:'142d23',flushGlass:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:{zs:[1.18,1.26,1.34,1.42,1.50]},prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='C313')Object.assign(item,{flare:0,lean:0,sash:[1.987,2.961],crewHalf:.25,crewWin:[.157,2.035,2.898],railGuard:true,sideSign:{bay:1,midBay:1,w:.72,b:3.085,t:3.275},glassTint:'142d23',flushGlass:true,ac:[[-3.478,2.813],[3.371,2.813]],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:{zs:[1.18,1.28,1.38,1.48]},prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='G315')Object.assign(item,{flare:0,lean:0,sash:[1.94,3.025],crewWin:[.158,1.977,2.876],sideSign:{bay:1,midBay:1,w:.70,b:3.12,t:3.27,lamps:true},railGuard:true,glassTint:'12332d',flushGlass:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='C311')Object.assign(item,{flare:0,lean:0,sash:[1.987,2.961],crewHalf:.25,crewWin:[.157,2.035,2.898],railGuard:true,sideSign:{bay:1,midBay:1,w:.72,b:3.085,t:3.275},glassTint:'142d23',flushGlass:true,signAt:{...item.signAt,kind:[0,3.31,.58,.215]},hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:{zs:[1.18,1.28,1.38,1.48]},prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='G211')Object.assign(item,{flare:0,lean:0,sash:[1.925,2.98],crewHalf:.255,crewWin:[.16,2.015,2.87],railGuard:true,sideSign:{bay:1,midBay:1,w:.71,b:3.09,t:3.28},glassTint:'24342a',flushGlass:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='T211')Object.assign(item,{flare:0,lean:0,sash:[1.925,2.98],crewHalf:.255,crewWin:[.16,2.015,2.87],railGuard:true,sideSign:{x:-8.77,midX:-8.77,w:.65,b:3.08,t:3.28},glassTint:'24342a',flushGlass:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='U113')Object.assign(item,{flare:0,lean:0,blindDetail:['岡山','OKAYAMA','','film'],railGuard:true,glassTint:'202f2a',hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='U115')Object.assign(item,{flare:0,lean:0,blindDetail:['岡山','','','orange'],sideSign:{x:-8.69,midX:-8.68,w:.70,b:3.04,t:3.29},glassTint:'26392f',railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='K115')Object.assign(item,{flare:0,lean:0,sideSign:{bay:-1,midBay:-1},railGuard:true,glassTint:'233129',scheme:[[3.202,3.268,'b01a30']],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='N115')Object.assign(item,{flare:0,lean:0,blindDetail:['長野','NAGANO','','paper'],sideSign:{x:-8.73,midX:-8.73,w:.72,b:3.045,t:3.29},glassTint:'23372e',railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='S115')Object.assign(item,{flare:0,lean:0,blindDetail:['高崎','TAKASAKI','','paper'],sideSign:{x:-8.73,midX:-8.73,w:.72,b:3.045,t:3.29},glassTint:'23372e',railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='T113')Object.assign(item,{flare:0,lean:0,lowTyphon:false,blindDetail:['東京','TOKYO','','paper'],sideSign:{x:-8.73,midX:-8.73,w:.72,b:3.045,t:3.29},glassTint:'23372e',railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='Y113')Object.assign(item,{flare:0,lean:0,blindDetail:['千葉','CHIBA','','paper'],sideSign:{x:-8.73,midX:-8.73,w:.72,b:3.045,t:3.29},glassTint:'23372e',railGuard:true,hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='W113')Object.assign(item,{flare:0,lean:0,blindDetail:["京都","KYOTO","","film"],railGuard:true,glassTint:"203227",hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='P07')Object.assign(item,{flare:0,lean:0,zones:undefined,sideSign:{bay:2,w:.94,b:3.06,t:3.29},blindDetail:['中野','NAKANO','','led'],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='P15')Object.assign(item,{flare:0,lean:0,zones:undefined,scheme:[[1.70,1.862,'3fa3dc'],[3.31,3.46,'3fa3dc']],sideSign:{bay:2,w:.94,b:3.06,t:3.29},blindDetail:['中野','NAKANO','','led'],hiDetail:{wipers:true,glass:true,lamps:true,skirt:true,coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='PKQ')Object.assign(item,{flare:0,lean:0,sideSign:{bay:1,w:.94,b:3.06,t:3.29},blindDetail:['横浜','YOKOHAMA','','film'],hiDetail:{wipers:true,glass:true,lamps:true,skirt:{hatches:false,bolts:false},coupler:true,side:{beads:false,prioritySeat:false,sill:true},under:true,roof:true}});
 if(id==='K231')Object.assign(item,{blindDetail:['東京','TOKYO','','orange']});
 if(id==='W207')Object.assign(item,{capTint:'18244a',windowBand:[1.925,2.99,'3a4050'],zones:[[1.46,1.71,'222c48'],[1.71,1.73,'e9e6dc'],[1.73,1.81,'e4793a']]});
 if(id==='W321')Object.assign(item,{windowBand:[1.925,2.99,'353d52'],zones:[[1.50,1.72,'1a2442'],[1.72,1.74,'eeeae0'],[1.74,1.82,'e57c3c']]});
 if(id==='W221')Object.assign(item,{zones:[[1.332,1.618,'9c9070'],[1.618,1.663,'2857bd'],[1.663,1.716,'7c634c']]});
 if(id==='H7000')Object.assign(item,{cabHalf:1.118,cabCeiling:3.07,roofTint:'4c4c4e',capTint:'2450b4'});
 if(id==='KSR1')Object.assign(item,{windows:2,split:.48,zones:[],scheme:[[1.615,1.655,'c9202c'],[1.700,1.775,'c9202c'],[3.118,3.4,'c9202c']],leafBelt:[[1.615,1.655,'c9202c'],[1.700,1.775,'c9202c']]});
 if(id==='W223')Object.assign(item,{blindDetail:['京都','KYOTO','','orange'],blindKind:'新快速'});
 if(id==='C383')Object.assign(item,{blindDetail:['長野','NAGANO','','film']});
 // B901 in Sobu yellow. Fit the coupler cutout after the S231 family defaults.
 // Estimated from the front photograph in the 2nd-train 3676 formation record.
 if(name==='S2319'){
  item.guard={bar:.565,post:.785,slant:.105,W:1.31,low:1.135,knee:.405,b:.235,t:.705,box:false};
  item.hiDetail={...item.hiDetail,skirt:{hatches:false,bolts:false}};
 }
 if(item.own)Object.assign(item,item.own);
 const east=['N233','Y233','S233','K231','S231','S2095','K2095','H233','K233','Y217','Y235'].includes(id);
 const common=east?{design:'east',longCab:true,join:9.238,crew:8.012,quarter:[8.508,9.201,2.432,2.959],flare:.081,base:.962,roof:3.646,
  frontWindows:[[-1.205,1.205,2.030,3.150]]}:{design:item.legacy?'wedge':'branch',flare:0};
 branchDatums[name]=item.datum||branchDatums[name]||branchDatums[item.like]||branchDatums[item.kin];
 const spec={id:name,localStock:true,body:item.paint?'white':item.legacy?'inox':'bright',
  ac:item.legacy?[[0,4.37]]:id==='G313'||id==='G315'?[[-3.478,2.813],[3.371,2.813]]:[[0,4.222]],
  ...common,...item,...branchDatums[name]};
 if(spec.paint)spec.tone=paintB3(spec.paint);
 else if(spec.steelTint)spec.tone=paintB3(spec.steelTint);
 if(spec.leafZones)spec.leafZones=spec.leafZones.map(([a,b,c,w])=>[a,b,paintB3(c),w]);
 if(spec.hoop){spec.hoopTone=paintB3(spec.hoop);spec.join=9.45;
  // KuHa E235-12 (RailFile): the hoop is the whole outline, upright from the sill to a
  // square top 5 cm above the roof, over a short lip. The sheet lies behind it.
  spec.quarter=[8.61,9.375,2.42,3.01];spec.quarterSplit=.5;
  spec.profile={knots:[.985,9.715,1.05,9.775,1.15,9.825,1.21,9.828,1.30,9.790,1.45,9.776,2.40,9.775,3.40,9.775,3.62,9.772,3.695,9.755],curve:.020,rad:.055,cap:.075}}
 // KuHa E217-2044 (RailFile): upright to the sill of the glass, then a steady rake. The
 // crew door, the single cab light and the seam are measured back from the tip.
 if(id==='Y217')Object.assign(spec,{join:9.30,crew:8.153,quarter:[8.655,9.265,2.465,3.05],quarterSplit:undefined,hiBandStop:9.00,
  profile:{knots:[.985,9.72,1.05,9.76,1.30,9.785,1.70,9.797,2.10,9.80,2.42,9.795,2.62,9.785,2.82,9.757,3.02,9.712,3.22,9.634,3.42,9.522,3.52,9.453,3.59,9.392,3.646,9.345],curve:.150,rad:.24,cap:.19}});
 if(id==='Y217')spec.frontWindows=[[-1.215,-.485,2.480,3.175],[-.212,.212,2.350,3.115],[.485,1.215,2.480,3.175]];
 if(spec.windowBand)spec.windowBand=[spec.windowBand[0],spec.windowBand[1],paintB3(spec.windowBand[2])];
 if(spec.faceRows)spec.faceRows=spec.faceRows.map(([z,c])=>[z,paintB3(c)]);
 if(spec.leafEndZones)spec.leafEndZones=spec.leafEndZones.map(([a,b,c])=>[a,b,paintB3(c)]);
 if(spec.leafBelt)spec.leafBelt=spec.leafBelt.map(([b,t,c])=>[b,t,paintB3(c)]);
 if(spec.capEdge)spec.capEdge=[spec.capEdge[0],paintB3(spec.capEdge[1])];
 for(const k of ['doorTint','skirtTint','capTint','leafTint','rim'])if(spec[k])spec[k]=paintB3(spec[k]);
 if(spec.zones)spec.zones=spec.zones.map(([a,b,c,w])=>[a,b,paintB3(c),w]);
 spec.scheme=spec.scheme.map(([a,b,c])=>[a,b,paintB3(c)]);
 localShapes[name]=spec;
}
// No hoses hang beside these couplers in the photographs.
for(const id of ['C233','KE5','H233','Y235','B205','J205'])localShapes[id].hiDetail={...localShapes[id].hiDetail,coupler:{pipes:false}};
for(const id of ['B205','J205'])localShapes[id].hiDetail.skirt={hatches:false,bolts:false};
// Destinations asked for with the lines of 28 December 2026. A role without words
// keeps the sign that localSign gives the class.
{
 const own=(id,plain,more)=>{localShapes[id].signs={...Object.fromEntries(plain.map(k=>[k,undefined])),...more}};
 own('G313',['Board','Return'],{Nakatsugawa:['普通','中津川','NAKATSUGAWA'],Shiojiri:['普通','塩尻','SHIOJIRI']});
 own('G315',['Board','Return'],{Nakatsugawa:['普通','中津川','NAKATSUGAWA'],Shiojiri:['普通','塩尻','SHIOJIRI'],Nagoya:['普通','名古屋','NAGOYA']});
 Object.assign(localShapes.M131.signs,{Hachioji:['普通','八王子','HACHIOJI']}); // keeps Hashimoto and Chigasaki
 own('Y233',['Board','Return'],{Rapid:['快速','八王子','HACHIOJI']});
 own('N233',['Omiya','Urawa','Return'],{OfunaRapid:['快速','大船','OFUNA'],OmiyaRapid:['快速','大宮','OMIYA']});
 Object.assign(localShapes.K2095.signs,{Rapid:['快速','大船','OFUNA']});
 Object.assign(localShapes.C313.signs,{Nakatsugawa:['普通','中津川','NAKATSUGAWA'],NakatsuRapid:['快速','中津川','NAKATSUGAWA'],Nagoya:['普通','名古屋','NAGOYA']});
 for(const id of ['W221','W223','W225'])localShapes[id].signs.Ogaki=['普通','大垣','OGAKI'];
}

// The local generators share the in-game unit-number convention.
// Only intermediate cars change here. No cab receives a new roof.
for(const id of ['P209','K2095','S2095','J231','S2319'])localShapes[id].pan=132;
for(const id of ['P05','T231','P15','P20'])localShapes[id].pan=292;
localShapes.P07.pan=330;
