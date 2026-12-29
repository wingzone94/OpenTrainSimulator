#pragma once
#include "BranchLines.h"
#include "SotetsuSites.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace ot::rail {
using BranchRoute=game::expansion::Route;
#include "BranchBoardSlots.inl"
struct BranchTrack{
    const game::expansion::Corridor* info=nullptr;
    void reset(const data::ResolvedPath& p){info=game::expansion::pathInfo(p.id);}
    bool active()const{return info!=nullptr;}
    bool at(double m)const{return info && (!info->offset() || m>=info->offset()-500.);}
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
            // Sheet after the Tokaido and San'yo boards.
            case BranchRoute::SagamiLine:return 544+i;
            case BranchRoute::TsurumiMain:return 562+i;
            case BranchRoute::TsurumiSea:return i<5?562+i:572+i-5;
            case BranchRoute::KoseiLine:return 576+i;
            case BranchRoute::YamatojiLine:return 598+i;
            case BranchRoute::JohokuLine:return 617+i;
            case BranchRoute::FreightFujisawa:return game::expansion::Board_fj[i];
            default:if(info && game::expansion::city(kind())){
                    const auto& part=game::expansion::cityPart(kind());
                    const int station=part.turned?info->count-1-i:i;
                    if(std::string_view(part.chain)=="kt" && station>=game::expansion::LateStation)
                        return game::expansion::LateBoard+station-game::expansion::LateStation;
                    return part.board+station;
                }
                if(info && game::expansion::tokaido(kind()))return 256+game::expansion::chain(kind()).station+i;
                return info && game::expansion::shinetsuLine(kind())?64+game::expansion::uenoStation(kind(),i):-1;
        }
    }
    int cars()const{
        switch(kind()){
            case BranchRoute::Gotemba:return 8;
            case BranchRoute::Negishi:case BranchRoute::Abiko:return 10;
            case BranchRoute::Uno:case BranchRoute::UnoUp:return 6;
            case BranchRoute::Usui:case BranchRoute::Shinetsu:case BranchRoute::AsamaUp:return 10;
            case BranchRoute::SagamiLine:return 4;
            case BranchRoute::TsurumiMain:case BranchRoute::TsurumiSea:return 3;
            case BranchRoute::KoseiLine:return 12;
            case BranchRoute::YamatojiLine:return 8;
            case BranchRoute::JohokuLine:return 4;
            case BranchRoute::FreightFujisawa:return 10;
            case BranchRoute::Shinano:return 8;
            case BranchRoute::KeihinTohoku:case BranchRoute::KeihinRefresh:case BranchRoute::KeihinNorth:case BranchRoute::ChuoLocal:
            case BranchRoute::TozaiThrough:case BranchRoute::ToyoThrough:case BranchRoute::OmeLine:
            case BranchRoute::ChuoEast:case BranchRoute::ChuoKofu:case BranchRoute::ShinonoiLine:case BranchRoute::ChuoWest:return 10;
            case BranchRoute::YamanoteOuter:case BranchRoute::YamanoteInner:case BranchRoute::YamanoteRefresh:return 11;
            case BranchRoute::MeguroDown:case BranchRoute::MeguroUp:
            case BranchRoute::YokohamaLine:case BranchRoute::ChuoKiso:return 8;
            case BranchRoute::ChuoRapid:case BranchRoute::ChuoExpress:case BranchRoute::OgakiUp:return 12;
            case BranchRoute::OkutamaLine:case BranchRoute::SagamiHachioji:return 4;
            case BranchRoute::NambuBranch:return 3;
            case BranchRoute::Myoko:return 6;
            case BranchRoute::OdakyuDown:case BranchRoute::OdakyuUp:case BranchRoute::EnoshimaDown:case BranchRoute::EnoshimaUp:
            case BranchRoute::EnoshimaSea:case BranchRoute::EnoshimaBack:case BranchRoute::TamaDown:case BranchRoute::TamaUp:
            case BranchRoute::ChiyodaJoban:case BranchRoute::JobanChiyoda:case BranchRoute::ToyokoDown:case BranchRoute::ToyokoUp:
            case BranchRoute::ToyokoOldDown:case BranchRoute::ToyokoOldUp:
            case BranchRoute::EbinaOgawa:case BranchRoute::ShonanOgawa:
            case BranchRoute::EbinaKawagoe:case BranchRoute::ShonanKawagoe:return 10;
            case BranchRoute::TokaidoShizuoka:return 12;
            case BranchRoute::TokaidoNagoya:case BranchRoute::TokaidoKansai:return 12;
            case BranchRoute::SanyoHimeji:case BranchRoute::SanyoOkayama:case BranchRoute::SanyoHiroshima:return 10;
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
               IslandSide,FencedTwin,FourRoads,ThreeIslands,
               // Yokokawa and Karuizawa until 1997: island, a middle road, side platform.
               IslandLoopSide,SideLoopIsland,
               // One island on the four-track line: the other pair runs past it.
               QuadIsland,
               // The same fenced twin seen from the down line, Musashi-Kosugi.
               FencedTwinDown};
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
            IslandLoopSide,IslandLoopSide,Opposed,SideIsland,SideIsland,Opposed,SideIsland,Opposed,SideIsland,SideIsland,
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
        // JR Musashi-Kosugi: one station for the Yokosuka Line, the through trains
        // to Sotetsu and the freight line, laid out as PlatformSites.h has it.
        if(info && (ex::sotokyuJr(kind()) || ex::freight(kind())) && std::string_view(info->stops[i].id)=="sk_musashikosugi")
            return ex::freight(kind())?FencedTwinDown:FencedTwin;
        if(info && ex::sotokyu(kind())){
            const char* row=kind()==BranchRoute::EbinaOgawa?ex::Shape_eo:kind()==BranchRoute::ShonanOgawa?ex::Shape_yo:
                            kind()==BranchRoute::EbinaKawagoe?ex::Shape_ek:ex::Shape_yk;
            return row[i]=='F'?FourRoads:row[i]=='O'?Opposed:row[i]=='T'?TwoIslands:Island;
        }
        if(info && ex::local(kind())){
            const char* row=kind()==BranchRoute::SagamiLine?ex::Shape_sm:kind()==BranchRoute::TsurumiMain?ex::Shape_tr:
                            kind()==BranchRoute::KoseiLine?ex::Shape_ks:kind()==BranchRoute::YamatojiLine?ex::Shape_ym:
                            kind()==BranchRoute::JohokuLine?ex::Shape_jh:kind()==BranchRoute::FreightFujisawa?ex::Shape_fj:ex::Shape_tu;
            return row[i]=='I'?Island:row[i]=='O'?Opposed:row[i]=='F'?FourRoads:row[i]=='R'?SingleRight:SingleLeft;
        }
        if(info && ex::city(kind())){
            const auto& part=ex::cityPart(kind());
            const char form=part.shapes[i];
            // The table names shapes along the chain; a turned run sees them mirrored.
            const bool turned=part.turned;
            return form=='F'?FourRoads:form=='O' || form=='Q'?Opposed:form=='T'?TwoIslands:form=='S'?(turned?IslandSide:SideIsland):
                   form=='L'?(turned?SingleRight:SingleLeft):form=='R'?(turned?SingleLeft:SingleRight):Island;
        }
        if(info && ex::tokaido(kind())){
            const char form=ex::TokaidoShape[ex::chain(kind()).station+i];
            if(form=='I' && quad(mark(i))>0.)return QuadIsland;
            // Totsuka: islands outside our pair, shared with the Yokosuka Line.
            if(kind()==BranchRoute::TokaidoEast && std::string_view(info->stops[i].id)=="tm_totsuka")return Opposed;
            return form=='F'?FourRoads:form=='O'?Opposed:form=='T'?TwoIslands:form=='S'?SideIsland:Island;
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
            case BranchRoute::AsamaUp:{
                const Shape other=se[game::expansion::uenoStation(kind(),i)];
                return other==SingleRight?SingleLeft:other==SingleLeft?SingleRight:
                       other==SideIsland?IslandSide:other==IslandSide?SideIsland:
                       other==IslandLoopSide?SideLoopIsland:other;
            }
            case BranchRoute::Abiko:return ab[i];
            case BranchRoute::Airport:return na[i];
            default:return info && game::expansion::shinetsu(kind())?se[game::expansion::chain(kind()).station+i]:SingleLeft;
        }
    }
    // Another railway beside ours. Lanes count outwards from our own pair; the
    // places at a station leave room for the platforms of that railway.
    static constexpr int Lanes=6;
    struct Beside {double lane[2][Lanes]={},slab[2][2]={};int slabs[2]={};};
    Beside beside(int i,const sagami::Plan& own)const{
        Beside b;
        namespace ex=game::expansion;
        for(int s=0;s<2;++s){
            const double sign=s?1.:-1.;
            double track=0.,edge=-1e9;
            for(int r=0;r<own.roads;++r)track=r?std::max(track,sign*own.tracks[r]):sign*own.tracks[r];
            for(int h=0;h<own.platforms;++h)edge=std::max(edge,sign*own.slabs[h]);
            const char form=info && ex::laned(kind())?ex::CityLaneStops[ex::laneIndex(kind())][s][i]:'.';
            const bool shut=edge>track; // our outer platform; its back serves the next track
            double at=shut?edge+4.84:track+4.;
            const auto put=[&](int k,double y){b.lane[s][k]=sign*y;};
            const auto deck=[&](double y){b.slab[s][b.slabs[s]++]=sign*y;};
            int k=0;
            if(form=='o'){
                deck(shut?edge+6.2:track+4.84);
                at=(shut?edge+6.2:track+4.84)+4.84;
                put(0,at);put(1,at+4.);deck(at+8.84);
                at+=13.68;k=2;
            }else for(int pair=0;pair<(form=='f'?2:form=='i'?1:0);++pair){
                put(k++,at);deck(at+4.84);put(k++,at+9.68);at+=13.68;
            }
            for(;k<Lanes;++k,at+=4.)put(k,at);
        }
        return b;
    }
    // How far a lane has parted from our own track, 0 none, 1 in place.
    double lane(double m,bool rightSide,int k)const{
        if(!info || !game::expansion::laned(kind()))return 0.;
        const double x=local(m);
        double open=0.;
        for(const auto& l:game::expansion::CityLanes)
            if(l.part==game::expansion::laneIndex(kind()) && (l.side>0)==rightSide && k>=l.first && k<l.first+l.count)
                open=std::max(open,std::min(ramp(x-l.from,220.),ramp(l.to-x,220.)));
        return open;
    }
    double neighbour(double m,bool rightSide,int k)const{
        const double open=lane(m,rightSide,k);
        const double own=rightSide?opposite(m):0.;
        if(open<=0.)return own;
        const int i=nearest(m);
        const double f=extension(m,i),common=rightSide?base(m)+4.+4.*k:-4.-4.*k;
        const double here=f>0.?beside(i,platform(pattern(i),i)).lane[rightSide?1:0][k]:common;
        return own+(common+(here-common)*f-own)*open;
    }
    sagami::Plan station(int i)const{
        auto p=platform(pattern(i),i);
        p.ownFaces=p.faces;
        if(!info || !game::expansion::laned(kind()))return p;
        const auto b=beside(i,p);
        for(int s=0;s<2;++s){
            for(int k=0;k<Lanes;++k)if(lane(mark(i),s,k)>.99 && p.roads<int(std::size(p.tracks)))p.tracks[p.roads++]=b.lane[s][k];
            for(int h=0;h<b.slabs[s];++h){
                bool used=false; // a platform only where its tracks have arrived
                for(int r=0;r<p.roads;++r)used=used || std::abs(b.slab[s][h]-p.tracks[r])<4.841;
                if(used)p.slabs[p.platforms++]=b.slab[s][h];
            }
        }
        for(int a=0;a<p.platforms;++a)for(int r=0;r<p.roads;++r){
            const double delta=p.slabs[a]-p.tracks[r];
            const double y=p.tracks[r]+(delta>0?1.97:-1.97);
            bool known=false;
            for(int e=0;e<p.faces;++e)known=known || std::abs(p.edges[e]-y)<.01;
            if(std::abs(delta)<4.841 && !known && p.faces<int(std::size(p.edges)))p.edges[p.faces++]=y;
        }
        return p;
    }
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
        case QuadIsland:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=17.68;
            p.roads=4;p.other=3;p.slabs[0]=4.84;p.right=true;break;
        case FencedTwin:
            p.tracks[1]=10.34;p.slabs[0]=4.84;p.slabs[1]=15.18;
            p.platforms=2;p.right=true;break;
        case FencedTwinDown:
            p.tracks[1]=10.34;p.slabs[0]=-4.84;p.slabs[1]=5.5;p.platforms=2;break;
        case IslandSide:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.roads=3;p.other=2;
            p.slabs[0]=4.84;p.slabs[1]=18.52;p.platforms=2;p.right=true;break;
        case TwoIslands:
            p.tracks[1]=9.68;p.tracks[2]=19.36;p.roads=3;p.other=2;
            p.slabs[0]=4.84;p.slabs[1]=14.52;p.platforms=2;p.right=true;break;
        case IslandLoopSide:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=17.68;p.roads=4;p.other=3;
            p.slabs[0]=4.84;p.slabs[1]=22.52;p.platforms=2;p.right=true;break;
        case SideLoopIsland:
            p.tracks[1]=4.;p.tracks[2]=8.;p.tracks[3]=17.68;p.roads=4;p.other=3;
            p.slabs[0]=-4.84;p.slabs[1]=12.84;p.platforms=2;break;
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
        // Blend to the common running roads at the nearest-station
        // boundary, even where 173 m of throat will not fit.
        const int neighbour=d>0.?i+1:i-1;
        const double available=neighbour<0 || neighbour>=info->count?173.:
            std::clamp(std::abs(mark(neighbour)-mark(i))*.5-10.*cars()-26.,1.,173.);
        const double t=std::clamp(1.-past/available,0.,1.);
        return t*t*(3.-2.*t);
    }
    // Nishi-Funabashi: the Musashino and Keiyo lines cross above the front of
    // our platforms, 10 m behind the stopping mark. Negative elsewhere.
    double crossHall()const{
        if(!info || !game::expansion::city(kind()))return -1.;
        for(int i=0;i<info->count;++i){
            const std::string_view id=info->stops[i].id;
            if(id.size()==18 && id.substr(3)=="nishifunabashi")return mark(i)-10.;
        }
        return -1.;
    }
    // Nihongi, trains towards Naoetsu. The platform roads end ahead of the
    // buffers; the running line passes on the right, and a siding under a snow
    // shed lies across it on the Nagano side. Layout after OpenStreetMap (ODbL),
    // distances rounded, all on one level.
    static constexpr double RefugeBack=430.,RefugeEnd=590.,Diamond=380.,Rejoin=330.,StubEnd=24.;
    double refugeStop()const{
        if(kind()!=BranchRoute::Myoko)return -1.;
        for(int i=0;i<info->count;++i)if(std::string_view(info->stops[i].id)=="se_nihongi")return mark(i);
        return -1.;
    }
    bool nearRefuge(double m)const{
        const double s=refugeStop();
        return s>0. && m>s-RefugeEnd-30. && m<s+Rejoin;
    }
    double bypass(double m)const{ // running line, right of the platform road
        const double x=m-refugeStop();
        return 22.*ramp(x+Diamond,190.)*ramp(Rejoin-x,220.);
    }
    double refuge(double m)const{return 5.6*ramp(refugeStop()-Diamond-m,95.);}
    // Where our own train is, 0 before it leaves the platform, 1 backing, 2 on.
    double ownRoad(double m,int phase)const{
        if(!phase || !nearRefuge(m))return 0.;
        return m<refugeStop()-Diamond?refuge(m):phase==2?bypass(m):0.;
    }
    static double ramp(double x,double d){
        const double t=std::clamp(x/d,0.,1.);
        return t*t*(3.-2.*t);
    }
    // Toyoko and Meguro lines side by side from Hiyoshi to Den-en-chofu. This
    // train keeps to the outer road; oncoming Toyoko trains use the far one.
    double quad(double m)const{
        // Four tracks from Kusatsu to Nishi-Akashi: fast trains keep outside.
        if(kind()==BranchRoute::TokaidoKansai)return ramp(local(m)-45700.,300.)*ramp(166400.-local(m),300.);
        if(game::expansion::city(kind())){
            for(const auto& q:game::expansion::CityQuads)if(q.part==game::expansion::cityIndex(kind()))
                return ramp(local(m)-q.from,300.)*ramp(q.to-local(m),300.);
            return 0.;
        }
        const double a=kind()==BranchRoute::EbinaOgawa?29800.:kind()==BranchRoute::ShonanOgawa?27000.:-1.;
        if(a<0.)return 0.;
        const double x=local(m)-a;
        return ramp(x,300.)*ramp(5500.-x,250.);
    }
    double base(double m)const{
        const double x=local(m);
        switch(kind()){
            case BranchRoute::Negishi:case BranchRoute::AsamaUp:return 4.;
            case BranchRoute::Airport:return 4.*ramp(game::expansion::TsuchiyaM-x,245.);
            case BranchRoute::Uno:case BranchRoute::UnoUp:{
                const double down=game::expansion::fromOkayama(kind(),x);
                return 4.*ramp(down-10600.,220.)*ramp(13400.-down,205.);
            }
            default:break;
        }
        if(game::expansion::sotokyu(kind()))return 4.*ramp(game::expansion::sotokyuSingle(kind())-x,220.)+8.*quad(m);
        if(game::expansion::tokaido(kind()))return 4.+8.*quad(m);
        if(game::expansion::city(kind())){
            double open=1.;
            for(const auto& s:game::expansion::CitySingles)if(s.part==game::expansion::cityIndex(kind()))
                open=std::min(open,std::max(ramp(s.from-x,220.),ramp(x-s.to,220.)));
            return 4.*open+8.*quad(m);
        }
        if(game::expansion::kosei(kind()) || game::expansion::freight(kind()))return 4.;
        // Double track between short single sections at either end.
        if(game::expansion::johoku(kind()))return 4.*ramp(x-450.,180.)*ramp(10750.-x,180.);
        if(game::expansion::tsurumi(kind()))return 4.*ramp(game::expansion::tsurumiSingle(kind())+60.-x,180.);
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
        const double q=quad(m),open=base(m)*(1.-q)+4.*inner*q;
        return open*(1.-f)+p.tracks[inner]*f;
    }
    bool hasSiding(double m,int inner=1)const{
        const int k=nearest(m);
        return k>=0 && inner>=1 && inner<station(k).other && (extension(m,k)>0. || quad(m)>0.);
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
        double out=ordinary+((rightSide?p.outer():p.left())-ordinary)*f;
        if(rightSide && nearRefuge(m))out=std::max({out,bypass(m)+2.,m<refugeStop()-Diamond?refuge(m)+2.:0.});
        if(info && game::expansion::laned(kind()))for(int n=0;n<Lanes;++n){
            if(lane(m,rightSide,n)<=0.)continue;
            const double y=neighbour(m,rightSide,n)+(rightSide?2.:-2.);
            out=rightSide?std::max(out,y):std::min(out,y);
        }
        return out;
    }
};
} // namespace ot::rail
