// Metres: x along the car, y across it, z above the rail. Returns dust, darkening,
// added roughness and the share of outer side wall. The inside stays clean.
struct FGrime {
  float hash(float2 q){float2 p=frac(q*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.x+p.y)*(p.x*1.7+3.1));}
  float at(float2 q){float2 i=floor(q),f=frac(q);f=f*f*(3.-2.*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+float2(1,1)),f.x),f.y);}
} G;
float3 p=PlaceCm*.01,n=normalize(Facing);
float s=p.y<0.?-1.:1.,above=smoothstep(.98,1.04,p.z);
float side=smoothstep(1.24,1.30,abs(p.y))*saturate((n.y*s-.3)*2.5)*above;
float under=1.-smoothstep(.98,1.05,p.z);
float nose=smoothstep(9.05,9.3,abs(p.x))*saturate((n.x*(p.x<0.?-1.:1.)-.25)*2.5)*above;
float roof=smoothstep(3.36,3.46,p.z)*saturate(n.z*2.);
float reach=max(length(ddx(p)),length(ddy(p)));
float fine=saturate(1.5-reach*45.),mid=saturate(1.5-reach*5.);
float big=G.at(float2(p.x*1.1+s*7.,p.z*1.6)),low=G.at(float2(p.x*.45+3.,p.y*.9+5.));
float trail=lerp(.5,G.at(float2(p.x*9.+s*31.,p.z*.55))*.62+G.at(float2(p.x*27.+s*11.,p.z*1.2))*.38,fine);
float amount=.35+.65*smoothstep(2.75,3.3,p.z)+.55*(1.-smoothstep(1.55,1.98,p.z));
float streak=side*smoothstep(.40,.72,trail)*min(1.,amount);
float sill=(side+nose*.45)*(1.-smoothstep(1.,1.55,p.z))*(.55+.9*(G.at(float2(p.x*2.3,p.z*3.+9.))-.25));
float spread=lerp(.5,G.at(float2(p.x*4.7,p.y*5.3)),mid)*.45+G.at(float2(p.x*1.15,p.y*2.1))*.55;
float spot=lerp(.5,G.at(float2(p.x*2.1+p.y*1.7,p.z*3.1+4.))*.6+G.at(float2(p.x*8.+p.y*6.,p.z*9.))*.4,mid);
float dust=saturate(under*(.10+.62*smoothstep(.28,.80,spot)+.22*saturate(n.z))*(.7+.3*low)+.32*saturate(sill));
float dark=saturate(streak*.23+side*.12*smoothstep(.35,.85,big)+side*.10*(1.-smoothstep(1.,2.1,p.z))+roof*(.08+.42*smoothstep(.25,.75,spread)));
return float4(dust,dark,side*(big-.5)*.12+dust*.25+dark*.3,side);
