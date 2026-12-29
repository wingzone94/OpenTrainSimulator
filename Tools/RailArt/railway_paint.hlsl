// Bright steel is a dull mid grey in daylight, and what hangs below the floor
// is seen in its own shade. A skirt in body colour keeps most of its light.
// A door leaf is a part of its own, about its own middle, with its face to -y.
float3 p=abs(PlaceCm)*.01;float z=PlaceCm.z*.01;
float leaf=step(p.x,.70)*step(p.y,.13)*step(1.05,z)*step(z,3.2)*Face;
float under=1.-smoothstep(.98,1.05,z);
float outside=saturate(max(smoothstep(1.24,1.30,p.y),max(smoothstep(9.05,9.3,p.x),max(smoothstep(3.36,3.46,z),under))));
float steel=smoothstep(.15,.50,Steel);
float end=smoothstep(8.9,9.3,p.x);
// Classes were drawn with lighter and darker steel. The light ones come down.
float sheet=min(.56,.22/max(.05,dot(Paint.rgb,float3(.3,.6,.1))));
float tone=lerp(1.,sheet,steel*max(outside,leaf))*lerp(1.,lerp(.19,.66,end),under);
// White lacquer in the sun keeps some room below pure white, so that a curved
// front still shows its shape. Bands and dark colours are left alone.
float white=smoothstep(.50,.85,min(Paint.r,min(Paint.g,Paint.b)))*(1.-steel);
tone*=lerp(1.,.72,white*max(outside,leaf));
float dirt=lerp(1.,lerp(.42,.7,end),under);
return float4(lerp(Paint.rgb*(1.-Soil.y)*tone,float3(.150,.122,.094)*dirt,Soil.x),Paint.a);
