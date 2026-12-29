struct FGrime {
  float hash(float2 q){float2 p=frac(q*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.x+p.y)*(p.x*1.7+3.1));}
  float at(float2 q){float2 i=floor(q),f=frac(q);f=f*f*(3.-2.*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+float2(1,1)),f.x),f.y);}
} G;
float2 q=PlaceCm.xz*.01;
float2 bend=float2(G.at(q*float2(1.9,1.3)+11.),G.at(q*float2(2.3,1.7)+37.))-.5;
// Long horizontal rolls in sheet steel break up the reflected horizon.
// Fade before the narrow bands project to less than two pixels.
float footprint=max(length(ddx(q)),length(ddy(q)));
float resolved=1.-smoothstep(.035,.105,footprint);
float roll=G.at(q*float2(.54,4.6)+19.)-.5;
float2 slope=bend*float2(.034,.046)+float2(0.,roll*.038*resolved);
return normalize(float3(Flat.xy+slope*Soil.w*Steel,Flat.z));
