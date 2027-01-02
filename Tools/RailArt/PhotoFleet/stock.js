// Photographic survey, in metres. X towards cab, U right in a face-on photograph
// (the driver's side), Z from top of rail. The Unreal adapter reflects U once.
// Physical stop datums are kept separate. See references.md for uncertainty.
const stock={
 T3020:{name:'東急3020系',variant:'通常塗装',head:'3121',tail:'3821',cars:8,half:1.394,roof:3.64,base:.982,join:8.733,
   doors:[-7.65,-2.85,1.95,6.75],bay:1.964,split:.34,crew:8.42,pivot:6.45,ac:[[-1.18,4.17]],design:'egg',body:'bright',top:'meguro'},
 T3000:{name:'東急3000系',variant:'従来塗装',head:'3112',tail:'3812',cars:8,half:1.394,roof:3.65,base:.995,join:8.94,
   doors:[-7.52,-2.72,2.08,6.88],bay:2.044,split:.5,crew:8.56,ac:[[.12,4.45]],design:'three',body:'inox',top:'indigo'},
 T3000R:{name:'東急3000系',variant:'リニューアル塗装',head:'3112',tail:'3812',cars:8,half:1.394,roof:3.65,base:.995,join:8.94,
   doors:[-7.52,-2.72,2.08,6.88],bay:2.044,split:.5,crew:8.56,ac:[[.12,4.45]],design:'three',body:'inox',top:'meguro',renewed:true},
 T50504000:{name:'東急5050系4000番台',variant:'東横線',head:'4111',tail:'4011',cars:10,half:1.41,roof:3.645,base:.97,join:8.965,
   doors:[-7.51,-2.71,2.09,6.89],bay:1.97,split:.333,crew:8.56,ac:[[.21,4.3]],design:'five',body:'bright',top:'sakura',flare:.077},
 T5080:{name:'東急5080系',variant:'目黒線',head:'5184',tail:'5884',cars:8,half:1.394,roof:3.645,base:.97,join:8.965,
   doors:[-7.51,-2.71,2.09,6.89],bay:1.985,split:.34,crew:8.56,ac:[[.21,4.3]],design:'five',body:'inox',top:'indigo'},
 // Set 5162, the first renewed 5050, in service from 28 December 2026. Face,
 // skirt and side curve after the press photographs of 24 December 2026.
 T505:{name:'東急5050系',variant:'リニューアル塗装 5162編成',head:'5162',tail:'5862',cars:8,half:1.41,roof:3.645,base:.97,join:8.965,
   doors:[-7.51,-2.71,2.09,6.89],bay:1.97,split:.333,crew:8.56,ac:[[.21,4.3]],design:'five',body:'bright',top:'rouge',flare:.077,renewed:true,hue:'rouge'},
 // The eight car 5050 as built. The ten car sets are the 4000 numbers above.
 T50A:{name:'東急5050系',variant:'登場時の塗装 8両',head:'5155',tail:'5855',cars:8,half:1.41,roof:3.645,base:.97,join:8.965,
   doors:[-7.51,-2.71,2.09,6.89],bay:1.97,split:.333,crew:8.56,ac:[[.21,4.3]],design:'five',body:'bright',top:'sakura',flare:.077},
 S8000:{name:'相鉄8000系',variant:'グループカラー',head:'8701',tail:'8501',cars:10,half:1.465,roof:3.695,base:.98,join:8.835,
   doors:[-7.43,-2.61,2.21,7.03],bay:2.039,split:.5,crew:8.54,ac:[[-.03,4.025]],design:'wedge',body:'aluminium',top:'sblue',flare:.089},
 S9000:{name:'相鉄9000系',variant:'YOKOHAMA NAVYBLUE',head:'9704',tail:'9504',cars:10,half:1.465,roof:3.705,base:.974,join:8.87,
   doors:[-7.42,-2.61,2.2,7.01],bay:2.003,split:.5,crew:8.53,ac:[[-7.31,2.75],[1.51,10.83]],design:'naval',body:'night',flare:.096},
 S10000:{name:'相鉄10000系',variant:'機器更新車',head:'10702',tail:'10502',cars:10,half:1.475,roof:3.63,base:.987,join:8.93,
   doors:[-7.45,-2.65,2.15,6.95],bay:2.057,split:.64,crew:8.507,ac:[[-.12,4.2]],design:'east',body:'inox',top:'sblue',flare:.11},
 S11000:{name:'相鉄11000系',variant:'グループカラー',head:'11002',tail:'11902',cars:10,half:1.475,roof:3.646,base:.962,join:8.56,
   doors:[-7.45,-2.52,2.41,6.03],bay:2.073,split:.64,crew:8.023,ac:[[-.954,4.2]],design:'east',body:'bright',top:'sblue',flare:.105,longCab:true},
 HF01:{name:'521系',variant:'ハピラインふくい',head:'521-25',tail:'520-25',cars:2,half:1.475,roof:3.69,base:1.022,join:9.06,seam:8.21,
   doors:[-7.11,-.11,6.87],crew:8.63,ac:[[-2.85,3.58],[3.13,3.58]],design:'hokuriku',body:'inox',flare:.064}
};
const both=[-1,1];
const pi=Math.PI, tau=2*pi, abs=Math.abs, sin=Math.sin,cos=Math.cos,sqrt=Math.sqrt;
const clamp=(v,a=0,b=1)=>v<a?a:v>b?b:v;
const mix=(a,b,t)=>a+(b-a)*t;
const smooth=t=>clamp(t)*clamp(t)*(3-2*clamp(t));
const map=(p,a,b)=>clamp((p-a)/(b-a));
function at(x,knots){
 for(let i=2;i<knots.length;i+=2) if(x<=knots[i])
  return mix(knots[i-1],knots[i+1],map(x,knots[i-2],knots[i]));
 return knots[knots.length-1];
}
const samples=(a,b,n)=>Array.from({length:n+1},(_,i)=>mix(a,b,i/n));
const len=(a)=>Math.hypot(...a);
const sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]];
const add=(a,b)=>[a[0]+b[0],a[1]+b[1],a[2]+b[2]];
const mul=(a,s)=>[a[0]*s,a[1]*s,a[2]*s];
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
const unit=(a)=>mul(a,1/(Math.hypot(a[0],a[1],a[2])||1));
const lerp=(a,b,t)=>[mix(a[0],b[0],t),mix(a[1],b[1],t),mix(a[2],b[2],t)];
const hexRGB=hex=>[0,2,4].map(i=>parseInt(hex.substr(i,2),16)/255);
// These are sRGB starting estimates for inspection in neutral daylight,
// not measurements or claims of colour matching. Roughness, metallic, emission.
const palette={
 white:['f4f5f3',.265,.074],frost:['e1e5e5',.295,.101],porcelain:['f6f5f1',.247,.067],gleam:['fdfdfb',.259,.069],
 bright:['c4c4c0',.31,.69],inox:['afadaa',.343,.67],aluminium:['c2c2bf',.298,.49],satin:['a2a3a5',.34,.62],tin:['cbcdd0',.267,.72],
 mirror:['d2d2d1',.17,.89],polish:['e4e5e7',.225,.73],edge:['72797c',.33,.65],roof:['9f9e9d',.553,.36],ridge:['bdbab6',.4,.5],
 cast:['676967',.502,.57],steel:['575c5e',.423,.61],wheel:['423b37',.49,.6],tyre:['858684',.293,.86],hub:['514d48',.47,.51],
 bogie:['373431',.68,.24],gunmetal:['3a3c3f',.4,.38],tar:['222224',.7,.11],well:['121519',.755,.01],
 under:['2b2928',.77,.153],rust:['704638',.612,.32],grill:['44454a',.61,.4],wire:['413c33',.56,.56],brass:['b79051',.33,.64],
 rubber:['232528',.686,.013],rubber2:['35383a',.55,.087],seam:['1c1e23',.55,.09],seal:['0d1014',.465,.03],
 panel:['12151b',.174,.23],obsidian:['0b0e14',.182,.25],screen:['16191c',.271,.09],liner:['3a3737',.477,.21],
 shade:['202227',.21,.301],visor:['1f2a33',.115,.262],windscreen:['0c1b24',.079,.331],sea:['152b32',.116,.317],
 glass:['19242c',.149,.328],glaze:['162c36',.131,.321],window:['102227',.14,.34],cabclear:['16313c',.09,.31],clear:['233f48',.115,.31],
 led:['fff4d9',.192,.047,1.42],warm:['fff1be',.18,.103,1.67],beam:['fffff6',.127,.056,2.2],
 halo:['f2e9cb',.182,.24,.37],tail:['ff2920',.205,.161,1.065],unlit:['401b20',.223,.256],
 redglass:['711d1d',.239,.15],marker:['beb9a9',.186,.387],matrix:['f3ddbb',.193,.03,.64],jade:['48e6b8',.276,.014,.79],
 amber:['fcb069',.231,.022,.93],lcd:['48898d',.258,.046,.27],snow:['ebf2ef',.223,.015,.715],
 meguro:['38b9e7',.25,.078],pale:['66c7eb',.251,.069],renew:['66b9ee',.251,.073],indigo:['14356d',.266,.074],tky:['df142f',.244,.067],
 sakura:['de77a0',.259,.077],night:['14233e',.223,.18],nightTrim:['293e5a',.231,.24],sblue:['4288cd',.253,.108],slight:['79b1e6',.267,.074],
 sorange:['f27824',.284,.052],gray:['625f5f',.292,.387],nimbus:['4a4749',.317,.241],
 hapi:['ec2a82',.26,.069],petal:['fa6a9c',.285,.061],lime:['cce744',.28,.073],bud:['96ce57',.283,.07],
 jblue:['2166ae',.257,.099],jcream:['e9d5ad',.29,.08],grassIR:['84983b',.29,.067],irblue:['72cdee',.237,.051],irteal:['157eac',.28,.06],
 gold:['c6a652',.37,.48],ochre:['e8ba37',.508,0],seat:['3c536d',.866,0],upholstery:['614260',.86,0],navseat:['25354b',.84,0],
 desk:['3b4a4e',.61,.016],dial:['181916',.445,.082],sand:['c9b998',.44,.091],ivory:['e6dfce',.47,.035],
 darkfloor:['626361',.77,.05],factory:['444c52',.514,.137],cyan:['3b8899',.265,.017,.47],
 rouge:['e0323c',.251,.073]
};
const materials=Object.fromEntries(Object.entries(palette).map(([k,v])=>[k,[...hexRGB(v[0]),v[1],v[2],v[3]||0]]));
