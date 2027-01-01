// Car numbers follow the unitNumber order in BranchStock, not the direction
// of travel. W201 counts from JR Namba. Reverse the view only in the renderer.
'use strict';
function layout(shape,cars,...collectors) {
 const pan=collectors.reduce((mask,n)=>mask|(1<<(n-1)),0);
 return {shape,cars,pan};
}
module.exports={
 W201:layout('C201',6,2,4),
 K103:layout('B103',10,3,6,9),
 K201:layout('C201',10,3,5,9),
 K205:layout('Y205',10,3,6,9),
 K209:layout('S2095',10,3,8),
 U205:layout('Y205',8,2,6),
 U209:layout('S2095',8,2,6),
 U231:layout('S231',8,2,6),
};
