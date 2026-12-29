// Share of mirror-like metal. Outer walls and door leaves are brushed steel.
float3 p=abs(PlaceCm)*.01;
float leaf=step(p.x,.70)*step(p.y,.13)*step(1.05,p.z)*step(p.z,3.2)*Face;
float brushed=saturate(max(Soil.w,max(leaf,smoothstep(9.05,9.3,p.x))));
return Steel*(1.-.9*Soil.x)*(1.-.62*brushed);
