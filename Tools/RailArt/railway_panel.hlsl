struct FGrime {
  float hash(float2 q){float2 p=frac(q*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.x+p.y)*(p.x*1.7+3.1));}
  float at(float2 q){float2 i=floor(q),f=frac(q);f=f*f*(3.-2.*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+float2(1,1)),f.x),f.y);}
} G;
float2 q=PlaceCm.xz*.01;
float2 bend=float2(G.at(q*float2(1.9,1.3)+11.),G.at(q*float2(2.3,1.7)+37.))-.5;
return normalize(float3(Flat.xy+bend*.032*Soil.w*Steel,Flat.z));
