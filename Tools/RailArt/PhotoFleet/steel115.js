// Values of the 115/113 family that go with jnr115.js.
{
 const green=paintB3('2d4c34'),orange=paintB3('d86f25');
 for(const id of ['S115','T113']){
  const s=localShapes[id];
  Object.assign(s,{paint:'d86f25',doorTint:orange,tone:orange,skirtTint:undefined,
   faceRows:[[0,green],[1.780,orange],[3.190,green]],zones:[[0,1.780,green],[3.190,9,green]]});
 }
 // The Yokosuka colours use the same masks.
 for(const id of ['Y113','Y115']){const s=localShapes[id],[[,blue],[,cream]]=s.faceRows;Object.assign(s,{faceRows:[[0,blue],[1.780,cream],[3.190,blue]],zones:[[0,1.780,blue],[3.190,9,blue]]})}
 for(const id of ['S115','T113','Y113','Y115','N115','K115'])Object.assign(localShapes[id],{flushGlass:true,
  frontWindows:[[-1.343,-.520,2.415,3.060],[-.330,.330,2.415,3.050],[.520,1.343,2.415,3.060]],
  profile:{...localShapes[id].profile,knots:[1.007,9.720,1.043,9.738,1.092,9.746,1.641,9.752,2.028,9.753,2.303,9.753,2.927,9.738,3.110,9.728,3.215,9.712,3.310,9.684,3.400,9.640,3.480,9.582,3.550,9.512,3.610,9.434,3.645,9.370,3.663,9.315]}});
}
