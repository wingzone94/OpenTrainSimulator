#include "RegionalBody.h"
#include <array>
#include <cmath>
#include <cstring>
#include <iostream>

namespace art=ot::game::regional;
namespace ex=ot::game::expansion;
#define CHECK_ART(x) do { if(!(x)){std::cerr<<key<<" "<<role<<" at "<<__LINE__<<" "<<#x<<'\n';return 1;} }while(false)

// OTWorld driver and zoom centre lines, in local millimetres. A forward
// ray must pass through a pane and must not intersect the opaque cab shell.
bool hit(art::Pt eye,art::Pt ray,art::Pt a,art::Pt b,art::Pt c){
    const auto e=b-a,f=c-a,h=ray.cross(f),s=eye-a;
    const double det=e.dot(h);
    if(std::abs(det)<1.e-9)return false;
    const double u=s.dot(h)/det,v=ray.dot(s.cross(e))/det;
    return u>=0. && v>=0. && u+v<=1. && f.dot(s.cross(e))/det>0.;
}

int main(){
    unsigned pieces=0;
    for(const char* key:{"HK100","HK681","HK683","OT120","OT52","OT127","KB75",
                         "HR413","HR415","HR475","HR485","HR489","HR81"}){
        std::string_view role="model";
        const auto model=art::identify(key);
        CHECK_ART(model!=art::Model::None);
        int index=0;
        while(index<ex::StockCount && std::string_view(ex::Drivers[index].mesh)!=key)++index;
        CHECK_ART(index<ex::StockCount);
        const auto& type=ex::Drivers[index];
        double length=0.;
        for(int i=0;i<type.cars;++i){
            ot::data::PhysicalCar unit{};
            unit.series=type.series;unit.unitNumber=type.cars-i;
            const auto& layout=ot::game::carLayout(unit).geometry();
            const bool engine=model==art::Model::Sleeper81 && i==0;
            CHECK_ART(layout.portals==(engine?0:type.doors));
            length+=layout.pitch;
        }
        CHECK_ART(std::abs(length-type.cars*type.pitch)<.01);
        for(const char* part:{"End","Rear","Leaf","Mid","Pan","Idle","IdleBack","EndPan","RearPan","Fold"}){
            role=part;
            const bool night=model==art::Model::Sleeper81;
            const bool loco=night && role=="End";
            if(role=="Fold" && model!=art::Model::Diesel120 && !night)continue;
            if((role=="EndPan" || role=="RearPan") && model!=art::Model::Alpine127)continue;
            if((role=="Idle" || role=="IdleBack") && !art::express(model))continue;
            const bool pan=art::express(model) || art::jnr(model) || art::limited(model);
            if(role=="Mid" && !pan && !night)continue;
            if(role=="Pan" && !pan)continue;
            const bool door=role=="Leaf" || role=="Fold";
            const auto& datum=ot::game::BranchGeometry[index][night?!loco:role=="Mid" || role=="Pan" || role=="Idle" || role=="IdleBack"];
            CHECK_ART(datum.portals==(loco?0:ex::Drivers[index].doors));
            CHECK_ART(std::abs(datum.pitch-(night?(loco?18.6:21.3):ex::Drivers[index].pitch))<.01);
            art::Car mesh(model,datum);
            mesh.build(role);
            if(model==art::Model::HokuLocal && !door){
                CHECK_ART(std::abs(datum.pitch-20.5)<.001 && std::abs(datum.bogieCentres-13.8)<.001);
                CHECK_ART(std::abs(datum.doors[0]+7.405)<.001 && std::abs(datum.doors[1]-7.405)<.001);
                CHECK_ART(mesh.paint[art::Body].rgb==0xf6f7f8 && mesh.paint[art::Accent].rgb==0xc93640);
                // Count only full-height passenger panes on one side.
                int panes=0;
                const auto& glass=mesh.triangles[art::Pane];
                for(size_t i=0;i<glass.size();i+=18){
                    if(glass[i+1]==1388 && std::abs(glass[i])<6000)++panes;
                }
                CHECK_ART(panes==16);
            }
            if(night){
                art::Car green(model,datum,art::PaintScheme::Twilight);
                green.build(role);
                CHECK_ART(green.paint[art::Body].rgb!=mesh.paint[art::Body].rgb);
                CHECK_ART(green.triangles==mesh.triangles);
            }
            if(model==art::Model::Diesel120){
                CHECK_ART(std::abs(datum.pitch-16.3)<.001 && std::abs(datum.bogieCentres-10.8)<.001);
                art::Car west(model,datum,art::PaintScheme::Kameyama);
                west.build(role);
                CHECK_ART(west.paint[art::Stripe].rgb!=mesh.paint[art::Stripe].rgb);
                CHECK_ART(west.triangles[art::Pane]==mesh.triangles[art::Pane]);
                CHECK_ART(!west.bytes().empty());
            }
            const auto bytes=mesh.bytes();
            CHECK_ART(bytes.size()>80 && bytes.size()<10000000);
            auto read=[&](size_t indexByte){
                uint32_t value=0;std::memcpy(&value,bytes.data()+indexByte,4);return value;
            };
            CHECK_ART(read(0)==0x3344544f && read(4)>2 && read(4)<=art::Count);
            CHECK_ART(!mesh.triangles[art::Pane].empty());
            size_t cursor=8;
            double maxX=0,maxY=0,maxZ=0,minZ=9.;
            const art::Pt eye{datum.pitch*500.-2150.-ex::cabBack(index)*1000.,
                              -820.+ex::cabSide(index)*1000.,2655.+ex::cabRise(index)*1000.};
            const art::Pt rays[]={{8000,0,-1518},{8000,0,-392}};
            std::array<bool,2> glazing{};
            for(const auto& v:mesh.triangles){
                if(v.empty())continue;
                CHECK_ART(cursor+20<=bytes.size());
                CHECK_ART(v.size()%18==0 && read(cursor+16)==v.size()/18);
                cursor+=20+v.size()*2;
                for(size_t i=0;i<v.size();i+=18){
                    const auto vec=[&](size_t off){
                        return art::Pt{double(v[i+off]),double(v[i+off+1]),double(v[i+off+2])};
                    };
                    const auto a=vec(0),b=vec(6),c=vec(12),n=vec(3);
                    CHECK_ART((b-a).cross(c-a).dot(n)<0.);
                    if(role=="End")for(int k=0;k<2;++k)if(hit(eye,rays[k],a,b,c)){
                        CHECK_ART(&v==&mesh.triangles[art::Pane]);
                        glazing[k]=true;
                    }
                    CHECK_ART(std::abs(std::sqrt(n.dot(n))-32767.)<1.);
                    for(const auto p:{a,b,c}){
                        maxX=std::max(maxX,std::abs(p.x)*.001);
                        maxY=std::max(maxY,std::abs(p.y)*.001);
                        maxZ=std::max(maxZ,p.z*.001);
                        minZ=std::min(minZ,p.z*.001);
                    }
                    if(door)continue;
                    // No wall in the aperture after a platform door opens.
                    const auto centre=(a+b+c)*(.001/3.);
                    if(std::abs(std::abs(centre.y)-datum.halfWidth)>.08 || centre.z<=1.18 || centre.z>=3.11)continue;
                    const double halfDoor=ot::game::singleLeaf(datum)?.5*datum.leaf:datum.leaf;
                    for(int k=0;k<datum.portals;++k)
                        CHECK_ART(std::abs(centre.x-datum.doors[k])>=halfDoor-.005);
                }
            }
            CHECK_ART(cursor==bytes.size());
            if(role=="End")CHECK_ART(glazing[0] && glazing[1]);
            if(door){
                const double leaf=role=="Fold"?.5*datum.leaf:datum.leaf;
                CHECK_ART(std::abs(2.*maxX-leaf)<.025 && maxY<.05);
            }else{
                CHECK_ART(std::abs(2.*maxX-datum.pitch)<.12);
                if(!(minZ>=-.001 && minZ<=.002 && maxY<1.53 && maxZ>3.61 && maxZ<5.16))
                    std::cerr<<"bounds x/y/z "<<maxX<<' '<<maxY<<' '<<minZ<<' '<<maxZ<<'\n';
                CHECK_ART(minZ>=-.001 && minZ<=.002 && maxY<1.53 && maxZ>3.61 && maxZ<5.16);
                CHECK_ART((maxZ>4.9)==(loco || role=="Pan" || role=="EndPan" || role=="RearPan" || model==art::Model::HokuLocal));
            }
            ++pieces;
            std::cout<<key<<" "<<role<<" OTD3 "<<bytes.size()<<" bytes, "<<read(4)<<" materials\n";
        }
    }
    return pieces==62?0:1;
}
