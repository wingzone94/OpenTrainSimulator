#pragma once
#include "RegionalBodyTypes.h"
#include "CarLayout.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Original run-time coachwork. Build in metres in the driver's coordinate
// frame. The animated door leaves use the same datum as the fixed apertures.
namespace ot::game::regional {
struct Pt {
    double x,y,z;
    Pt operator+(Pt b)const{return {x+b.x,y+b.y,z+b.z};}
    Pt operator-(Pt b)const{return {x-b.x,y-b.y,z-b.z};}
    Pt operator*(double s)const{return {x*s,y*s,z*s};}
    double dot(Pt b)const{return x*b.x+y*b.y+z*b.z;}
    Pt cross(Pt b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    Pt unit()const{return (*this)*(1./std::max(1.e-12,std::sqrt(dot(*this))));}
    Pt mm()const{return {std::round(1000.*x),std::round(1000.*y),std::round(1000.*z)};}
};
constexpr Pt Ax{1,0,0},Ay{0,1,0},Az{0,0,1};
enum Finish {Body,Pane,Stripe,Accent,Seal,Metal,Iron,Head,Tail,Seat,Light,Count};
struct Surface {
    uint32_t rgb;
    float metal=.08f,rough=.5f,glow=0;
};
struct Builder {
    std::array<std::vector<int16_t>,Count> triangles;
    std::array<Surface,Count> paint;
    explicit Builder(Model kind):paint{{
        {0xf4f4ee},{0x667988},{0x28548e},{0x4aace4},
        {0x172028,.05f,.46f},{0xaab2bb,.72f,.35f},{0x3a4145,.55f,.7f},
        {0xffefb5,0.f,.18f,2.2f},{0xf8291d,0.f,.25f,1.3f},{0x426282},{0xfff1da,0.f,.33f,.38f}
    }}{
        switch(kind){
        case Model::HokuLocal:paint[Stripe].rgb=0x263d81;paint[Accent].rgb=0x269dcf;paint[Seat].rgb=0xbc6754;break;
        case Model::Alpine127:paint[Body]={0xb2bac0,.62f,.41f};paint[Stripe].rgb=0x36789f;paint[Accent].rgb=0x83ced4;break;
        case Model::Diesel120:paint[Body]={0xbcc4c9,.63f,.39f};paint[Stripe].rgb=0xe66226;paint[Accent].rgb=0xb02b27;paint[Seat].rgb=0x2d8685;break;
        case Model::Diesel52:paint[Body].rgb=0xffdfa8;paint[Stripe].rgb=0xc95029;paint[Accent].rgb=0x963c2a;paint[Seat].rgb=0x246584;break;
        case Model::Haku681:paint[Stripe].rgb=0xbc233f;paint[Accent].rgb=0x77818a;break;
        case Model::Haku683:paint[Stripe].rgb=0xb61e39;paint[Accent].rgb=0x49525d;paint[Head].rgb=0xe4f6ff;paint[Seat].rgb=0x7c4455;break;
        case Model::Kasuga75:paint[Body]={0xb3bfca,.67f,.43f};paint[Stripe].rgb=0xf6751f;paint[Seat].rgb=0x446a8b;break;
        case Model::Hok413:paint[Body].rgb=0xefebdf;paint[Stripe].rgb=0x30599e;break;
        case Model::Nanao415:paint[Body].rgb=0xb72d3e;paint[Stripe].rgb=0x9d2e3a;break;
        case Model::Hok475:paint[Body].rgb=0x9d2f42;paint[Stripe].rgb=0xf6d298;paint[Seat].rgb=0x31719f;break;
        case Model::Limited485:case Model::Limited489:
            paint[Body].rgb=0xfce1aa;paint[Stripe].rgb=0xaa2939;paint[Accent].rgb=0xbc952d;break;
        case Model::Sleeper81:paint[Body].rgb=0x103872;paint[Stripe].rgb=0xe0b663;paint[Accent].rgb=0xb34e62;break;
        default:break;
        }
    }
    // UE front faces have clockwise winding. Quantise before computing
    // normals so a detail smaller than a millimetre cannot emit bad data.
    void triangle(Finish mat,Pt a,Pt b,Pt c,Pt outward,bool both=false){
        a=a.mm();b=b.mm();c=c.mm();
        Pt n=(b-a).cross(c-a);
        if(n.dot(n)<1.)return;
        if(n.dot(outward)>0.){std::swap(b,c);n=n*(-1.);}
        n=n.unit()*(-32767.);
        auto& dest=triangles[mat];
        auto corner=[&](Pt p,Pt v){
            for(double q:{p.x,p.y,p.z,v.x,v.y,v.z})dest.push_back(int16_t(std::round(q)));
        };
        corner(a,n);corner(b,n);corner(c,n);
        if(both){n=n*(-1.);corner(a,n);corner(c,n);corner(b,n);}
    }
    void quad(Finish mat,Pt a,Pt b,Pt c,Pt d,Pt outward,bool both=false){
        triangle(mat,a,b,c,outward,both);triangle(mat,a,c,d,outward,both);
    }
    void plane(Finish mat,Pt p,Pt u,Pt v,Pt n,bool both=false){
        quad(mat,p-u-v,p+u-v,p+u+v,p-u+v,n,both);
    }
    void block(Finish mat,Pt p,Pt x,Pt y,Pt z){
        for(double s:{-1.,1.}){
            plane(mat,p+x*s,y,z,x*s);
            plane(mat,p+y*s,x,z,y*s);
            plane(mat,p+z*s,x,y,z*s);
        }
    }
    void box(Finish mat,double x,double y,double z,double l,double w,double h){
        block(mat,{x,y,z},Ax*(l*.5),Ay*(w*.5),Az*(h*.5));
    }
    void rod(Finish mat,Pt a,Pt b,double radius,int slices=6){
        const Pt axis=(b-a).unit(),u=axis.cross(std::abs(axis.z)>.95?Ay:Az).unit()*radius,v=axis.cross(u);
        Pt prev=u;
        for(int i=1;i<=slices;++i){
            const double theta=6.283185307179586*i/slices;
            const Pt now=u*std::cos(theta)+v*std::sin(theta);
            quad(mat,a+prev,b+prev,b+now,a+now,prev+now);
            triangle(mat,a,a+prev,a+now,axis*(-1.));
            triangle(mat,b,b+prev,b+now,axis);
            prev=now;
        }
    }
    // Non-empty groups retain their relative order, opaque first and
    // translucent glass second. OTD3 group data follows its own header.
    std::vector<uint8_t> bytes()const{
        if(triangles[Body].empty() || triangles[Pane].empty())return {};
        std::vector<uint8_t> data;
        auto write=[&](const auto& value){
            const auto* p=reinterpret_cast<const uint8_t*>(&value);
            data.insert(data.end(),p,p+sizeof(value));
        };
        uint32_t groups=0;
        size_t size=8;
        for(const auto& v:triangles)if(!v.empty()){++groups;size+=20+2*v.size();}
        data.reserve(size);
        write(uint32_t(0x3344544f));write(groups);
        for(size_t i=0;i<triangles.size();++i){
            const auto& v=triangles[i];
            if(v.empty())continue;
            write(paint[i].rgb);write(paint[i].metal);write(paint[i].rough);write(paint[i].glow);
            write(uint32_t(v.size()/18));
            const auto* p=reinterpret_cast<const uint8_t*>(v.data());
            data.insert(data.end(),p,p+v.size()*sizeof(int16_t));
        }
        return data;
    }
};

enum class PaintScheme {Standard,Twilight,Kameyama};
struct Car:Builder {
    const Model model;
    const CarGeometry& geometry;
    const double half,width;
    const bool fast,classic,hk,alpine,night,kame;
    Car(Model type,const CarGeometry& g,PaintScheme scheme=PaintScheme::Standard):Builder(type),model(type),geometry(g),
        half(g.pitch*.5),width(g.halfWidth),fast(express(type)),classic(type==Model::Diesel52),
        hk(type==Model::HokuLocal),alpine(type==Model::Alpine127),night(type==Model::Sleeper81),
        kame(type==Model::Diesel120 && scheme==PaintScheme::Kameyama){
        if(kame){paint[Stripe].rgb=0x67478e;paint[Accent].rgb=0x795798;}
        if(night && scheme==PaintScheme::Twilight){paint[Body].rgb=0x174135;paint[Stripe].rgb=0xe6bd56;paint[Accent].rgb=0x174135;}
    }
    // Livery follows the real apertures; none of these stripes crosses an
    // opening. Single sliding doors carry the same colours in local space.
    void belt(double x0,double x1,double y,double side,double z0,double z1,bool leaf=false){
        auto stripe=[&](Finish mat,double a,double b){
            a=std::max(z0,a);b=std::min(z1,b);
            if(b>a)plane(mat,{(x0+x1)*.5,y+side*.004,(a+b)*.5},Ax*((x1-x0)*.5),Az*((b-a)*.5),Ay*side);
        };
        if(kame){stripe(Stripe,1.045,1.232);stripe(Stripe,3.123,3.34);return;}
        if(model==Model::Kasuga75){stripe(Stripe,1.635,1.794);stripe(Stripe,3.12,3.23);return;}
        if(model==Model::Hok413){stripe(Stripe,1.375,1.725);return;}
        if(model==Model::Nanao415)return;
        if(model==Model::Hok475){stripe(Stripe,1.75,3.016);return;}
        if(limited(model)){stripe(Stripe,1.239,1.39);stripe(Stripe,1.834,2.943);return;}
        if(night){stripe(Stripe,1.275,1.337);stripe(Stripe,1.413,1.475);stripe(Stripe,3.108,3.179);return;}
        if(classic){stripe(Stripe,.9,1.83);stripe(Accent,1.83,1.865);return;}
        if(fast){
            stripe(Accent,.92,1.31);stripe(Stripe,1.52,model==Model::Haku683?1.87:1.83);
            if(model==Model::Haku683)stripe(Stripe,3.03,3.21);
        }else if(alpine){
            stripe(Stripe,1.54,1.72);stripe(Accent,1.72,1.88);stripe(Stripe,3.135,3.205);
        }else if(hk){
            stripe(Stripe,1.21,1.53);stripe(Accent,1.53,1.735);stripe(Stripe,1.8,1.86);
            stripe(Accent,3.12,3.25);
        }else{
            stripe(Stripe,1.48,1.68);stripe(Accent,1.69,1.825);stripe(Stripe,3.08,3.2);
        }
        if(!leaf && (alpine || model==Model::Diesel120))for(double z:{1.19,1.26,1.33})stripe(Metal,z,z+.022);
    }
    void leaf(bool fold){
        const double a=geometry.leaf*(fold?.25:.5)-.006,b=a*(classic?.73:alpine?.69:.76);
        const double low=classic?1.82:1.88,high=classic?2.74:2.92;
        box(Body,0,0,.5*(1.10+low),a*2,.044,low-1.10);
        box(Body,0,0,.5*(3.13+high),a*2,.044,3.13-high);
        for(double side:{-1.,1.}){
            box(Body,(a+b)*.5*side,0,(low+high)*.5,a-b,.044,high-low);
            box(Seal,b*side,0,(low+high)*.5,.036,.046,high-low);
            box(Seal,a*side,0,2.115,.012,.05,2.03);
        }
        for(double z:{low,high})box(Seal,0,0,z,b*2,.046,.036);
        plane(Pane,{0,0,(low+high)*.5},Ax*b,Az*((high-low)*.5),Ay*(-1.));
        belt(-a,a,-.022,-1.,1.10,low,true);
        belt(-a,a,-.022,-1.,high,3.13,true);
        box(Metal,0,-.023,1.148,a*1.96,.013,.065);
    }
    // Inner and outer waist, with a narrow fold above the skirt.
    void shell(double x0,double x1,double side,double bottom,double top){
        const double y=side*width;
        box(Body,(x0+x1)*.5,y-side*.023,(bottom+top)*.5,x1-x0,.046,top-bottom);
        belt(x0,x1,y,side,bottom,top);
    }
    void sideBay(double a,double b,double s,bool shortBay){
        const double y=s*width;
        const double z0=classic?1.885:fast || limited(model)?1.93:1.91;
        const double z1=classic?2.755:fast || limited(model)?2.77:jnr(model)?2.935:2.95;
        const double len=b-a;
        if(len<.47){if(len>.01)shell(a,b,s,1.04,3.34);return;}
        shell(a,b,s,1.04,z0);shell(a,b,s,z1,3.34);
        // HK100 has eight large fixed windows between its two 1 m doors:
        // the 12.1 m bay therefore divides at about 1.51 m, not 1.76 m.
        const double spacing=shortBay?2.5:classic?1.33:fast || limited(model) || night?1.97:
            model==Model::Hok475?1.59:hk?1.51:alpine?1.58:1.71;
        const int n=std::max(1,int(std::round(len/spacing)));
        // 681 side glass is a flush continuous band with only a seal line
        // between panes. 683 glass is one independent window per two seat
        // rows, separated by a wide black-painted pillar.
        const double step=len/n,post=classic?.14:model==Model::Haku683?.34:
            model==Model::Haku681?.06:alpine?.10:.116;
        for(int i=0;i<=n;++i){
            const double x=a+i*step;
            const double u=std::max(a,x-post*.5),v=std::min(b,x+post*.5);
            box(fast?Seal:limited(model) || model==Model::Hok475?Stripe:Body,(u+v)*.5,y-.023*s,(z0+z1)*.5,v-u,.046,z1-z0);
            if(i==n)break;
            const double l=x+post*.5,r=x+step-post*.5,c=(l+r)*.5,mid=.5*(z0+z1);
            plane(Pane,{c,y-.016*s,mid},Ax*((r-l)*.5),Az*((z1-z0)*.5),Ay*s);
            const Finish frame=classic?Metal:Seal;
            for(double edge:{l,r})box(frame,edge,y-.018*s,mid,.032,.056,z1-z0);
            for(double h:{z0,z1})box(frame,c,y-.018*s,h,r-l,.056,.045);
            if(classic || jnr(model) || (alpine && !shortBay && i%2==0))
                box(frame,c,y-.015*s,classic?2.35:2.65,r-l,.042,.033);
            if((hk || jnr(model)) && !shortBay)box(Metal,c,y-.015*s,mid,.035,.047,z1-z0);
            if(!shortBay && s<0.){
                for(double side:{-1.,1.}){
                    const double sy=side*.86;
                    const double cushion=fast?.74:.66;
                    if(night){
                        if(side>0.){
                            for(double h:{1.419,2.396})box(Seat,c,.49,h,step-.081,1.603,.15);
                            box(Body,l,.49,2.119,.055,1.631,1.984);
                        }
                    }else if(alpine && side>0.)box(Seat,c,sy+.28,1.59,step-.085,.48,.16);
                    else {
                        box(Seat,c,sy,1.58,cushion,.81,.16);
                        box(Seat,c-.36,sy,1.96,.14,.84,.79);
                        if(fast || limited(model))box(Light,c-.285,sy,2.24,.012,.59,.25);
                    }
                }
            }
        }
    }
    // A curved roof panel with chamfered shoulders. The two ends of the
    // express shell share this section with the first ring of the nose.
    Pt shoulder(double x,double s,int section)const{
        static constexpr double f[]={1.,.978,.914,.768,.545,.29,0.};
        static constexpr double h[]={0.,.092,.168,.235,.281,.308,.316};
        // The aluminium 683 roof sits about 60 mm below the steel 681 roof.
        return {x,s*width*f[section],3.34+h[section]*(classic?1.19:
            model==Model::Haku683?.94:fast?1.13:1.)};
    }
    void saloon(double a,double b,bool endCab,bool rearCab){
        const double middle=(a+b)*.5;
        box(Iron,middle,0,1.03,b-a,width*2.-.10,.155);
        box(Body,middle,0,1.119,b-a,width*2.-.085,.024);
        box(Body,middle,0,3.31,b-a,width*2.-.095,.052);
        for(double side:{-1.,1.}){
            const double y=side*width;
            // No interior objects ahead of the driving eye or in the doorway.
            double x=a;
            for(int k=0;k<=geometry.portals;++k){
                const bool end=k==geometry.portals;
                const double hole=singleLeaf(geometry)?geometry.leaf*.5:geometry.leaf;
                const double to=end?b:geometry.doors[k]-hole;
                const bool cab=(!k && rearCab) || (end && endCab);
                if(cab && (fast || limited(model)) && end && b<half-2.){
                    const double partition=half-3.98;
                    sideBay(x,partition,side,false);
                    sideBay(partition,b,side,true);
                }else sideBay(x,to,side,cab || (fast && !k));
                if(end)break;
                const double door=geometry.doors[k];
                box(Body,door,y-side*.025,3.235,2*hole,.05,.21);
                belt(door-hole,door+hole,y,side,3.13,3.34);
                for(double dir:{-1.,1.})box(Seal,door+dir*(hole+.01),y,2.11,.019,.073,2.05);
                box(Metal,door,y-side*.033,1.09,2*hole+.03,.155,.045);
                rod(Metal,{door-hole-.108,y-side*.139,1.16},{door-hole-.108,y-side*.139,3.22},.018);
                x=door+hole;
            }
            for(int i=0;i<6;++i){
                quad(i<2?Body:Metal,shoulder(a,side,i),shoulder(b,side,i),
                    shoulder(b,side,i+1),shoulder(a,side,i+1),{0,side,1});
                if((!fast && !limited(model)) || !endCab || b>half-2.)triangle(Body,{b,0,3.34},shoulder(b,side,i),shoulder(b,side,i+1),Ax);
                triangle(Body,{a,0,3.34},shoulder(a,side,i),shoulder(a,side,i+1),Ax*(-1.));
            }
            quad(classic?Stripe:fast?Accent:Metal,{a,y,1.05},{b,y,1.05},{b,y-side*.105,.914},{a,y-side*.105,.914},{0,side,-1});
            box(Light,middle,side*.61,3.264,b-a-.32,.113,.032);
            if(!fast && !classic){
                box(Metal,middle,side*.94,3.16,b-a-.42,.026,.026);
                for(int j=-3;j<=3;++j)if(std::abs(j)*1.44<half-3.35)
                    box(Metal,1.44*j,side*.94,3.214,.032,.032,.11);
            }
        }
    }
    void wheels(bool streamlined=false){
        const bool engine=night && geometry.portals==0;
        // HK100, 681, 683, E127 and KiHa 120 all run on 860 mm wheels.
        // Their bogie wheelbases are 2.1 m, except the KiHa 120 at 1.9 m.
        const double radius=engine?.49:classic?.426:
            hk || fast || alpine || model==Model::Diesel120?.43:.415;
        const double wheelbase=engine?1.25:model==Model::Diesel120?.95:
            hk || fast || alpine?1.05:1.03;
        for(double end:{-1.,1.}){
            const double pivot=end*geometry.bogieCentres*.5;
            box(Iron,pivot,0,.726,1.65,1.98,.234);
            for(double x:{pivot-wheelbase,pivot+wheelbase}){
                rod(Iron,{x,-.89,radius},{x,.89,radius},.081,8);
                for(double s:{-1.,1.}){
                    const double gauge=.534*s;
                    rod(Iron,{x,gauge,radius},{x,.671*s,radius},radius,16);
                    rod(Metal,{x,.672*s,radius},{x,.688*s,radius},radius*.80,12);
                    box(Seal,x,.868*s,radius,.352,.38,.30);
                    rod(Iron,{x,s*.91,radius},{x,s*1.118,radius},.116,8);
                    box(Iron,x,s*.883,.686,.285,.24,.22);
                }
            }
            for(double s:{-1.,1.}){
                box(Iron,pivot,s*.946,.613,wheelbase*2.22,.22,.197);
                rod(Seal,{pivot,.861*s,.652},{pivot,.861*s,.889},.27,10);
                for(double d:{-1.,1.}){
                    box(Metal,pivot+.72*d,s*1.07,.568,.116,.056,.342);
                    rod(Iron,{pivot+.52*d,s*1.046,.52},{pivot+1.23*d,s*1.046,.777},.045);
                }
            }
            if(streamlined && end>0. && model==Model::Haku681){
                // Retractable coupler behind its closed nose cover.
                box(Stripe,end*(half-.10),0,.80,.20,.64,.36);
                box(Seal,end*(half-.012),0,.80,.024,.50,.27);
            }else if(streamlined && end>0. && model==Model::Haku683){
                // Fixed, exposed coupler: shank and head, no cover.
                box(Iron,end*(half-.16),0,.82,.32,.18,.17);
                box(Iron,end*(half-.035),0,.82,.07,.36,.30);
                box(Metal,end*(half-.008),0,.82,.016,.20,.12);
            }else{
                const double face=end*(half-.2);
                box(Iron,face,0,.814,.38,.37,.23);
                box(Seal,end*(half-.061),0,.822,.092,.497,.32);
                box(Metal,end*(half-.022),0,.832,.026,.17,.103);
            }
        }
        if(engine)return; // EF81 has a third bogie here.
        const double room=geometry.bogieCentres-4.15;
        for(double s:{-1.,1.}){
            const int groups=diesel(model)?4:5;
            const double stride=room/groups;
            for(int j=0;j<groups;++j){
                const double x=(j+.5)*stride-room*.5;
                if((j==0 || j+1==groups) && s<0.)
                    rod(Iron,{x-stride*.43,s*.88,.696},{x+stride*.43,s*.88,.696},.203,10);
                else{
                    const double h=classic?.42:j%2?.49:.586;
                    box(Iron,x,.761*s,.955-h*.5,stride-.15,.711,h);
                    box(j%2?Metal:Seal,x,1.129*s,.94-h*.5,stride-.23,.034,h*.69);
                    for(int k=0;k<3;++k)box(Iron,x,s*1.157,.84-h*.5+.071*k,stride-.34,.041,.021);
                }
            }
            if(model==Model::Haku683)box(Accent,0,s*1.223,.81,room+.53,.05,.327);
            else if(model==Model::Haku681)box(Seal,0,s*1.17,.78,room+.30,.04,.24); // recessed closing plate, no skirt
        }
        if(diesel(model) || model==Model::Kasuga75){
            const bool dual=classic || model==Model::Kasuga75;
            for(int j=0;j<(dual?2:1);++j){
                const double x=dual?2.85*(2*j-1):0.;
                box(Seal,x,0,.615,1.83,.86,.54);
                rod(Iron,{x-.71,.229,.397},{x+.89,.229,.397},.108,8);
                rod(Metal,{x-.78,-.321,.47},{x+.76,-.321,.47},.074,6);
            }
        }
    }
    void roof(bool pan){
        if(classic){
            for(int j=-4;j<=4;++j){
                const double x=j*1.84;
                box(Iron,x,0,3.743,.38,.441,.095);
                box(Metal,x,0,3.816,.468,.514,.08);
            }
            for(double d:{-1.,1.})rod(Iron,{2.9*d,.5,3.58},{2.9*d,.5,3.939},.119,8);
            return;
        }
        // 683-8000 carries one roof air-conditioning unit; the 681
        // trailer/green arrangement modelled here carries two indoor units.
        const int units=model==Model::Haku681 || model==Model::Diesel120?2:1;
        const double drop=model==Model::Haku683?.06:0.;
        for(int j=0;j<units;++j){
            const double x=units==1?(model==Model::Haku683?-.2:-.45):(j?2.13:-2.19);
            const double length=units==1?(model==Model::Haku683?4.0:4.7):2.27;
            box(Iron,x,0,3.703-drop,length,1.531,.139);
            box(Metal,x,0,3.843-drop,length-.102,1.498,.219);
            for(double sign:{-1.,1.}){
                for(int k=-1;k<=1;++k)
                    box(Iron,x,.753*sign,3.848-drop+.045*k,length-.22,.012,.024);
                const double at=x+length*.236*sign;
                rod(Iron,{at,0,3.938-drop},{at,0,3.973-drop},.41,12);
                for(int k=-2;k<=2;++k)box(Metal,at,.116*k,3.986-drop,.614,.024,.025);
            }
        }
        if(hk){
            // Roof-mounted dynamic-brake resistor grid, opposite the
            // pantograph. Its exact bay position is an estimate.
            box(Iron,-4.7,0,3.69,2.2,1.08,.13);
            for(int k=-4;k<=4;++k)box(Metal,-4.7+.22*k,0,3.765,.09,.92,.025);
        }
        if(!pan)return;
        const double x=hk?4.89:-5.43;
        if(hk || fast){
            // KP30 (HK100) and WPS27C (681/683) are lower-frame
            // cross-arm pantographs, not single-arm collectors.
            diamond(x,drop);
        }else{
            // E127-100 PS34 single-arm collector.
            for(double y:{-.49,.49}){
                for(double dx:{-.68,.68})rod(Body,{x+dx,y,3.58},{x+dx,y,3.858},.078);
                box(Iron,x,y,3.841,1.66,.115,.083);
                rod(Iron,{x+.46,y,3.91},{x-.81,y*.57,4.458},.047);
                rod(Iron,{x-.81,y*.57,4.458},{x+.28,y*.59,5.018},.039);
            }
            for(double dx:{.16,.41})rod(Iron,{x+dx,-.875,5.047},{x+dx,.875,5.047},.032);
        }
        if(fast)for(int k=0;k<3;++k)
            rod(Seal,{4.+k*.5,.26,3.68-drop},{4.+k*.5,.26,4.056-drop},.089);
    }
    // Gangway bellows between cars. Only the two outermost units carry
    // head/tail lights. Keep a clear sight line over the driver's desk.
    void endWall(double d,bool cab,bool head,bool tail){
        const double x=d*(half-.39);
        const Pt normal=Ax*d;
        if(!cab){
            for(double s:{-1.,1.})
                box(Body,x,s*(width+.44)*.5,2.205,.074,width-.44,2.27);
            box(Body,x,0,3.229,.076,.88,.222);
            for(int j=0;j<3;++j){
                for(double y:{-.496,.496})box(Seal,x+d*(.06+j*.115),y,2.112,.109,.135,2.048);
                box(Seal,x+d*(.06+j*.115),0,3.134,.109,1.085,.104);
            }
            box(Iron,x+d*.155,0,1.108,.43,1.08,.064);
            return;
        }
        const double wide=width-.15;
        const double bottom=classic?1.998:hk?1.876:alpine?1.95:1.93;
        const double top=classic?2.911:alpine?3.055:3.01;
        const auto path=[&](double y,double h){
            const double t=std::abs(y)/width;
            const double lean=std::max(0.,h-bottom)*(hk?.072:classic?.015:.047);
            return Pt{d*(half-.2-(classic?.11:.155)*t*t*t-lean*(1.-t*t*t)),y,h};
        };
        auto panel=[&](Finish mat,double lo,double hi,double base,double cap){
            quad(mat,path(lo,base),path(hi,base),path(hi,cap),path(lo,cap),normal,mat!=Pane);
        };
        const Finish mask=classic?Body:hk || kame?Stripe:Seal;
        const Finish front=classic || hk || kame?Stripe:alpine?Body:Metal;
        for(double side:{-1.,1.}){
            const double lip=width*side;
            const double y[]={0.,.31,.387,.465,.86,wide-.01,width-.057,width};
            for(int i=0;i<7;++i){
                const double l=y[i]*side,r=y[i+1]*side;
                panel(front,l,r,1.02,1.443);
                panel(classic?Stripe:alpine?Stripe:hk?Body:Stripe,l,r,1.443,1.65);
                panel(classic || kame?Stripe:Accent,l,r,1.65,1.813);
                panel(mask,l,r,1.813,bottom);
                panel(i==0 || i==3 || i==4?Pane:mask,l,r,bottom,top);
                panel(mask,l,r,top,3.109);
                panel(classic?Body:hk || kame?Stripe:Seal,l,r,3.109,3.34);
            }
            quad(front,path(lip,1.02),{x,lip,1.02},{x,lip,3.34},path(lip,3.34),Ay*side,true);
            for(int i=0;i<6;++i){
                const Pt a=shoulder(x,side,i),b=shoulder(x,side,i+1);
                const Pt c={path(a.y,3.34).x,a.y,a.z},e={path(b.y,3.34).x,b.y,b.z};
                quad(Body,a,b,e,c,Az);
                quad(classic?Body:hk || kame?Stripe:Metal,c,e,path(b.y,3.34),path(a.y,3.34),normal,true);
            }
            // Perimeter seals, wiper and grab rail.
            auto detail=[&](Finish mat,Pt a,Pt b,double depth,double radius){
                rod(mat,a+normal*depth,b+normal*depth,radius);
            };
            detail(Seal,path(side*.41,1.13),path(side*.41,3.20),.022,.026);
            // 683 gangway ends carry a front handrail; 681 ends do not.
            if(model!=Model::Haku681)
                detail(Metal,path(side*.47,1.29),
                    path(side*.47,model==Model::Haku683?2.55:1.747),.036,.019);
            if(hk){
                // One-man stainless side mirror, kept inside the
                // 3.165 m overall width as far as the mesh bound allows.
                detail(Metal,path(side*1.36,2.58),Pt{d*(half-.16),side*1.49,2.62},0.,.016);
                box(Seal,d*(half-.16),side*1.50,2.54,.045,.04,.30);
            }
            detail(Seal,path(side*.48,bottom),path(side*1.06,bottom+.184),.03,.015);
            detail(Seal,path(side*.877,bottom+.13),path(side*1.146,bottom+.228),.034,.021);
            // HK100 headlights are a pair above the gangway door, not
            // lamps over the cab windows. Tail lamps stay below the wipers.
            const double lz=classic?3.391:hk?3.20:1.638;
            const double ly=classic?.14:hk?.17:.937;
            const Pt lens=path(side*ly,lz);
            const auto bulb=[&](Pt p,Finish mat,double radius){
                rod(Seal,p-normal*.011,p+normal*.043,radius+.031,10);
                rod(mat,p+normal*.041,p+normal*.051,radius,12);
            };
            if(model==Model::Diesel120){
                // Rectangular head and tail lamps flank the gangway door.
                const Pt at=path(side*.54,1.58);
                box(Seal,at.x+d*.02,at.y,1.58,.07,.21,.25);
                box(head?Head:Metal,at.x+d*.062,at.y,1.58,.025,.16,.19);
                box(Seal,at.x+d*.02,at.y,1.27,.07,.21,.17);
                box(tail?Tail:Seal,at.x+d*.062,at.y,1.27,.025,.16,.12);
            }else if(classic || hk)bulb(lens,head?Head:Metal,classic?.1:.075);
            else{
                box(Seal,lens.x+d*.022,lens.y,lens.z,.105,.418,.206);
                for(double delta:{-.085,.085})bulb(path(side*ly+delta,lz)+normal*.064,head?Head:Metal,.067);
            }
            if(model!=Model::Diesel120)
                bulb(path(side*1.075,classic?1.564:1.302),tail?Tail:Seal,.056);
            if(fast) // upper pair above the gangway cab windows
                bulb(path(side*.45,3.21),head?Head:Metal,
                    model==Model::Haku683?.058:.045);
            if(!classic){
                const Pt a=path(side*.385,1.03),b=path(side*1.282,1.03);
                quad(Iron,a,b,b+Pt{-.09*d,-.064*side,-.716},a+Pt{-.04*d,0.,-.716},normal,true);
                rod(Metal,{a.x-.035*d,a.y,.336},{b.x-.09*d,b.y-.062*side,.336},.029);
            }else{
                rod(Seal,{x,.55*side,1.091},{x+.103*d,.549*side,.604},.038);
                box(Iron,x+.04*d,.886*side,.932,.116,.44,.112);
            }
        }
        if(!head && !tail){
            for(double y:{-.44,.44})box(Seal,d*(half-.092),y,2.13,.173,.092,2.26);
            box(Seal,d*(half-.092),0,3.224,.173,.95,.107);
        }
        if(hk){
            // Destination indicator beside the headlight pair, and the
            // comb-toothed snow plough fitted at both HK100 bogies.
            box(Seal,d*(half-.196),-.84*d,3.19,.053,.62,.21);
            for(int k=-3;k<=3;++k)
                box(Iron,d*(half-.30),.18*k,.19,.07,.07,.30);
        }else if(!classic)box(Seal,d*(half-.196),0,3.19,.053,.786,.21);
    }
    // The continuous roof and side tapers of the non-gangway Hakutaka
    // driving car end in a swept, three-pane windscreen over the fairing.
    void prow(double join,bool head){
        const bool late=model==Model::Haku683;
        struct Ring {double x,w,lo,waist,glass,cap;};
        const Ring rim[]={
            {join,width,.925,1.515,2.42,3.34},
            {half-2.94,late?1.37:1.40,.874,1.54,2.514,3.45},
            {half-2.39,late?1.245:1.291,.805,1.58,2.49,3.444},
            {half-1.59,late?1.12:1.161,.705,1.55,2.438,2.576},
            {half-.93,late?.937:1.007,.65,1.55,2.18,2.27},
            {half-.483,late?.651:.721,.671,1.49,1.946,2.012},
            {half-.182,late?.289:.354,.813,1.458,1.631,1.69}
        };
        const auto point=[](const Ring& r,double s,int h){
            switch(h){
            case 0:return Pt{r.x,r.w*s*.87,r.lo};
            case 1:return Pt{r.x,r.w*s*.965,r.waist-.216};
            case 2:return Pt{r.x,r.w*s,r.waist};
            case 3:return Pt{r.x,r.w*s,r.waist+.305};
            case 4:return Pt{r.x,r.w*s*.995,r.glass};
            default:return Pt{r.x,r.w*s*.888,r.cap};
            }
        };
        auto crown=[&](int i,double s,int j){
            if(i==0)return shoulder(join,s,j);
            const Ring& r=rim[i];
            const double angle=j*1.5707963267948966/6.;
            const double bow=(i==1 || i==2?.40:i==3?.13:.072);
            return Pt{r.x+(i==2?.116:i==3?.178:0.)*std::sin(angle),r.w*s*.888*std::cos(angle),r.cap+bow*std::sin(angle)};
        };
        for(double side:{-1.,1.}){
            for(int i=0;i<6;++i){
                const auto& a=rim[i];const auto& b=rim[i+1];
                for(int h=0;h<5;++h){
                    const Finish mat=h==0?Accent:h==2 && i<4?Stripe:h==4 && i<=2?Pane:Body;
                    quad(mat,point(a,side,h),point(b,side,h),point(b,side,h+1),point(a,side,h+1),
                        {.48,side,0},mat!=Pane);
                }
                for(int j=0;j<6;++j){
                    const Finish mat=i==2?(j==0?Seal:Pane):i==3 && late && j<2?Accent:Body;
                    quad(mat,crown(i,side,j),crown(i,side,j+1),crown(i+1,side,j+1),crown(i+1,side,j),
                        {1.,side*.5,1.},mat!=Pane);
                    if(i==2 || i==3)
                        rod(Seal,crown(i,side,j),crown(i,side,j+1),i==2?.034:.042);
                }
                if(i<3)rod(Seal,point(a,side,4),point(b,side,4),.049);
                if(i==1 || i==2)rod(Seal,point(a,side,4),point(a,side,5),.053);
                if(i==0){
                    quad(Body,{join,width*side,.925},{join,width*side,3.34},
                        point(a,side,5),point(a,side,0),Ay*side,true);
                    // Frame the side window rather than blocking the forward pane.
                    rod(Seal,point(a,side,5),point(b,side,5),.035);
                }
            }
            for(int j=0;j<6;++j)triangle(Body,{rim[6].x,0.,1.566},crown(6,side,j),crown(6,side,j+1),Ax);
            for(int h=0;h<5;++h)triangle(h<1?Accent:Body,{rim[6].x,0.,1.566},point(rim[6],side,h),point(rim[6],side,h+1),Ax);
            rod(Seal,crown(2,side,1),crown(3,side,1),.032);
            const double dx=late?.12:0.;
            const Pt a={half-1.458+dx,.996*side,1.689},b={half-.672+dx,.702*side,1.577};
            const Pt n={.575,side*.818,.118};
            const Pt u=(b-a)*.5;
            const Pt v=Az*(late?.12:.096);
            const Pt p=(a+b)*.5+n*.088;
            if(late){
                // 683: head and tail lamps in one elongated housing.
                block(Seal,p,u,v,n*.052);
            }else{
                // 681: separate round housings for each lamp.
                for(double t:{-.49,.43,.84})
                    rod(Seal,p+u*t+n*.015,p+u*t+n*.075,.105,10);
            }
            for(double t:{-.49,.43})rod(head?Head:Metal,p+u*t+n*.046,p+u*t+n*.097,late?.083:.069,10);
            rod(head?Seal:Tail,p+u*.84+n*.049,p+u*.84+n*.098,.055,8);
            rod(Seal,crown(3,side,4),crown(3,side,2)+Pt{-.068,0.,.108},.021);
            {
                // Upper headlight pair above the windscreen. The 683
                // lamps sit outside the glass; the 681 pair is modelled
                // nearly flush, as the real lamps are inside the cab.
                const Pt at=crown(2,side,4);
                const Pt out=Pt{.65,side*.18,.74}.unit();
                const double proud=late?.065:.028;
                rod(Seal,at-out*.01,at+out*proud,late?.078:.062,10);
                rod(head?Head:Metal,at+out*(proud-.012),at+out*(proud+.012),
                    late?.058:.045,10);
            }
        }
        triangle(Accent,{rim[6].x,0.,1.566},point(rim[6],1.,0),point(rim[6],-1.,0),Ax);
        for(int i=0;i<6;++i)quad(Iron,point(rim[i],1.,0),point(rim[i],-1.,0),
            point(rim[i+1],-1.,0),point(rim[i+1],1.,0),Az*(-1.));
        rod(Seal,crown(2,1.,6),crown(3,1.,6),.024);
        box(Iron,half-2.84,0,1.62,2.19,2.12,.147);
    }
#include "RegionalWest.inl"
    void build(std::string_view role){
        if(role=="Leaf" || role=="Fold"){leaf(role=="Fold");return;}
        if(night || limited(model) || model==Model::Kasuga75 || jnr(model)){west(role);return;}
        const bool front=role=="End" || role=="EndPan",rear=role=="Rear" || role=="RearPan",terminal=front || rear;
        const bool twin=hk || diesel(model);
        const bool joint=role=="Idle",backJoint=role=="IdleBack";
        const double a=-half+.39,b=fast && terminal?half-3.85:half-.39;
        saloon(a,b,terminal || joint,twin || backJoint);
        if(fast && terminal)prow(b,front);
        else endWall(1.,terminal || joint,front,rear);
        endWall(-1.,twin || backJoint,false,twin && diesel(model));
        wheels(fast && terminal);
        const bool pan=hk || role=="Pan" || (alpine && (role=="EndPan" || role=="RearPan"));
        roof(pan);
    }
};
}
