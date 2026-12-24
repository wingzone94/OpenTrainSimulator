#pragma once
#include "BranchLines.h"
#include "SotetsuSites.h"
#include <algorithm>
#include <cmath>

namespace ot::rail {
using BranchRoute=game::expansion::Route;
#include "BranchBoardSlots.inl"
struct BranchTrack{
    const game::expansion::Corridor* info=nullptr;
    void reset(const data::ResolvedPath& p){info=game::expansion::pathInfo(p.id);}
    bool active()const{return info!=nullptr;}
    bool at(double m)const{return info && (!info->offset() || m>=info->offset());}
    BranchRoute kind()const{return info?info->route:BranchRoute::None;}
    double local(double m)const{return m-(info?info->offset():0);}
    double mark(int i)const{return info->offset()+info->stops[i].m;}
    int board(int i)const {
        switch(kind()){
            case BranchRoute::Gotemba:return Board_gt[i];
            case BranchRoute::Negishi:return Board_ng[i];
            case BranchRoute::Uno:return Board_un[i];
            case BranchRoute::UnoUp:return Board_un[info->count-1-i];
            case BranchRoute::Abiko:return Board_ab[i];
            case BranchRoute::Airport:return Board_na[i];
            case BranchRoute::EbinaOgawa:return game::expansion::Board_eo[i];
            case BranchRoute::ShonanOgawa:return game::expansion::Board_yo[i];
            case BranchRoute::EbinaKawagoe:return game::expansion::Board_ek[i];
            case BranchRoute::ShonanKawagoe:return game::expansion::Board_yk[i];
            default:return info && game::expansion::shinetsu(kind())?64+game::expansion::chain(kind()).station+i:-1;
        }
    }
    int cars()const{
        switch(kind()){
            case BranchRoute::Gotemba:return 8;
            case BranchRoute::Negishi:case BranchRoute::Abiko:return 10;
            case BranchRoute::Uno:case BranchRoute::UnoUp:return 6;
            case BranchRoute::Usui:case BranchRoute::Shinetsu:return 10;
            case BranchRoute::Shinano:return 8;
            case BranchRoute::Myoko:return 6;
            case BranchRoute::EbinaOgawa:case BranchRoute::ShonanOgawa:
            case BranchRoute::EbinaKawagoe:case BranchRoute::ShonanKawagoe:return 10;
            default:return 15;
        }
    }
    int nearest(double m)const{
        if(!info)return -1;
        const double here=local(m)+10.*cars();
        int i=0;
        while(i+1<info->count && here>.5*(info->stops[i].m+info->stops[i+1].m))++i;
        return i;
    }
    // Driver's right is positive. IslandSide has two roads around the near
    // platform, then a third next to an outside platform. A fenced twin has
    // staggered single faces, never an opening on both sides of track 2.
    enum Shape{SingleLeft,SingleRight,Island,Opposed,TwoIslands,SideIsland,
               IslandSide,FencedTwin,FourRoads,ThreeIslands};
    Shape pattern(int i)const{
        static constexpr Shape gt[]={
            Island,Island,Opposed,SingleLeft,IslandSide,SingleLeft,Island,Opposed,Island,Island,
            IslandSide,SingleRight,Island,FencedTwin,Island,SingleRight,Island,SingleRight,Island};
        static constexpr Shape ng[]={
            Island,Island,Island,Island,Opposed,Island,Island,Opposed,Opposed,Opposed,TwoIslands,Island};
        static constexpr Shape un[]={
            Island,Opposed,Opposed,Opposed,SingleRight,Opposed,Opposed,TwoIslands,
            Opposed,Opposed,Opposed,SingleRight,Opposed,Opposed,Island};
        static constexpr Shape ab[]={
            Island,FencedTwin,Island,Island,Opposed,Opposed,Opposed,Opposed,Opposed,Island};
        static constexpr Shape na[]={
            FourRoads,Island,Island,SideIsland,Opposed,FourRoads,Opposed,FourRoads,SingleLeft,Island};
        // Ueno - Naoetsu. Layouts are simplified and partly inferred; long
        // yards beside the running lines are not platforms of this service.
        static constexpr Shape se[]={
            FourRoads,Island,FourRoads,FourRoads,Island,FourRoads,Island,Island,Opposed,SideIsland,
            SideIsland,SideIsland,Island,SideIsland,Opposed,FourRoads,FourRoads,SideIsland,SideIsland,SideIsland,
            SideIsland,SideIsland,Island,FourRoads,Opposed,SideIsland,SideIsland,SideIsland,Island,Opposed,
            SideIsland,FourRoads,Opposed,SideIsland,SideIsland,Opposed,SideIsland,Opposed,SideIsland,SideIsland,
            Opposed,SideIsland,SideIsland,Opposed,SideIsland,SideIsland,Opposed,SideIsland,Opposed,SideIsland,
            Island,SideIsland,Opposed,FourRoads,Island,Opposed,SideIsland,Opposed,Opposed,SideIsland,
            SideIsland,Island,Island,SideIsland,Island,Opposed,SingleRight,SideIsland,Island,FourRoads};
        static_assert(std::size(se)==std::size(game::expansion::ShinetsuStops),"Shin'etsu stop order changed");
        static_assert(std::size(gt)==std::size(game::expansion::GotembaStops) &&
                      std::size(ng)==std::size(game::expansion::NegishiStops) &&
                      std::size(un)==std::size(game::expansion::UnoStops) &&
                      std::size(ab)==std::size(game::expansion::AbikoStops) &&
                      std::size(na)==std::size(game::expansion::AirportStops),"Station stop order changed");
        namespace ex=game::expansion;
        static_assert(std::size(ex::Shape_eo)==std::size(ex::EbinaOgawaStops)+1 && std::size(ex::Shape_yo)==std::size(ex::ShonanOgawaStops)+1 &&
                      std::size(ex::Shape_ek)==std::size(ex::EbinaKawagoeStops)+1 && std::size(ex::Shape_yk)==std::size(ex::ShonanKawagoeStops)+1,"Through line stop order changed");
        if(info && ex::sotokyu(kind())){
            const char* row=kind()==BranchRoute::EbinaOgawa?ex::Shape_eo:kind()==BranchRoute::ShonanOgawa?ex::Shape_yo:
                            kind()==BranchRoute::EbinaKawagoe?ex::Shape_ek:ex::Shape_yk;
            return row[i]=='F'?FourRoads:row[i]=='O'?Opposed:row[i]=='T'?TwoIslands:Island;
        }
        switch(kind()){
            case BranchRoute::Gotemba:return gt[i];
            case BranchRoute::Negishi:return ng[i];
            case BranchRoute::Uno:return un[i];
            case BranchRoute::UnoUp:{
                // Left-hand running: islands and loops stay right of the driver.
                const Shape other=un[info->count-1-i];
                return other==SingleRight?SingleLeft:other==SingleLeft?SingleRight:other;
            }
            case BranchRoute::Abiko:return ab[i];
            case BranchRoute::Airport:return na[i];
            default:return info && game::expansion::shinetsu(kind())?se[game::expansion::chain(kind()).station+i]:SingleLeft;
        }
    }
    sagami::Plan station(int i)const{return platform(pattern(i),i);}
    static sagami::Plan platform(Shape shape,int i){
        sagami::Plan p{};
        p.index=i;p.roads=2;p.platforms=1;p.other=1;
        switch(shape){
        case SingleRight:case SingleLeft:
            p.right=shape==SingleRight;p.other=0;p.roads=1;p.slabs[0]=p.right?4.84:-4.84;break;
        case Opposed:
            p.tracks[1]=4.;p.platforms=2;p.slabs[0]=-4.84;p.slabs[1]=8.84;break;
        case Island:
            p.tracks[1]=9.68;p.slabs[0]=4.84;p.right=true;break;
        case ThreeIslands:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=23.36;p.tracks[4]=27.36;p.tracks[5]=37.04;
            p.roads=6;p.other=5;p.slabs[0]=4.84;p.slabs[1]=18.52;p.slabs[2]=32.2;
            p.platforms=3;p.right=true;break;
        case FourRoads:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=23.36;
            p.roads=4;p.other=3;p.slabs[0]=4.84;p.slabs[1]=18.52;p.platforms=2;p.right=true;break;
        case FencedTwin:
            p.tracks[1]=10.34;p.slabs[0]=4.84;p.slabs[1]=15.18;
            p.platforms=2;p.right=true;break;
        case IslandSide:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.roads=3;p.other=2;
            p.slabs[0]=4.84;p.slabs[1]=18.52;p.platforms=2;p.right=true;break;
        case TwoIslands:
            p.tracks[1]=9.68;p.tracks[2]=19.36;p.roads=3;p.other=2;
            p.slabs[0]=4.84;p.slabs[1]=14.52;p.platforms=2;p.right=true;break;
        case SideIsland:
            p.tracks[1]=4.;p.tracks[2]=13.68;p.roads=3;p.other=2;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;p.platforms=2;break;
        }
        for(int a=0;a<p.platforms;++a)for(int r=0;r<p.roads;++r){
            const double delta=p.slabs[a]-p.tracks[r];
            if(std::abs(delta)<4.841)p.edges[p.faces++]=p.tracks[r]+(delta>0?1.97:-1.97);
        }
        return p;
    }
    double extension(double m,int i)const{
        const double d=m-mark(i);
        const double past=std::max(d-26.,-d-20.*cars()-26.);
        const double t=std::clamp(1.-past/173.,0.,1.);
        return t*t*(3.-2.*t);
    }
    static double ramp(double x,double d){
        const double t=std::clamp(x/d,0.,1.);
        return t*t*(3.-2.*t);
    }
    double base(double m)const{
        const double x=local(m);
        switch(kind()){
            case BranchRoute::Negishi:return 4.;
            case BranchRoute::Airport:return 4.*ramp(game::expansion::TsuchiyaM-x,245.);
            case BranchRoute::Uno:case BranchRoute::UnoUp:{
                const double down=game::expansion::fromOkayama(kind(),x);
                return 4.*ramp(down-10600.,220.)*ramp(13400.-down,205.);
            }
            default:break;
        }
        if(game::expansion::sotokyu(kind()))return 4.*ramp(game::expansion::sotokyuSingle(kind())-x,220.);
        if(!game::expansion::shinetsu(kind()))return 0.;
        const double g=x+game::expansion::chain(kind()).metre;
        return 4.*std::max({ramp(221100.-g,220.),ramp(g-246300.,220.)*ramp(254500.-g,220.)});
    }
    // Ramps end at exactly zero on the open single line. AI encounters
    // can use the loop only between the two platform clearances.
    double opposite(double m)const{
        if(!info)return 4.;
        const int k=nearest(m);
        const double f=extension(m,k),common=base(m);
        if(f<=0.)return common;
        const auto p=station(k);
        return common+(p.tracks[p.other]-common)*f;
    }
    double siding(double m,int inner=1)const{
        const int k=nearest(m);
        if(k<0)return 0.;
        const auto p=station(k);
        if(inner<1 || inner>=p.other)return opposite(m);
        const double f=extension(m,k);
        return base(m)*(1.-f)+p.tracks[inner]*f;
    }
    bool hasSiding(double m,int inner=1)const{
        const int k=nearest(m);
        return k>=0 && extension(m,k)>0. && inner>=1 && inner<station(k).other;
    }
    bool right(double m)const{
        const int k=nearest(m);
        return k>=0 && station(k).right;
    }
    double edge(double m,bool rightSide)const{
        const int k=nearest(m);
        const auto p=station(k);
        const double f=extension(m,k);
        const double ordinary=rightSide?base(m)+2.:-2.;
        return ordinary+((rightSide?p.outer():p.left())-ordinary)*f;
    }
};
} // namespace ot::rail
