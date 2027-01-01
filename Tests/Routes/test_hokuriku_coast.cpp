#include "DepartureBoard.h"
#include "GroundLevel.h"
#include "BranchTerrain.h"
#include "Transfers.h"
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#define COAST_CHECK(x) do { if(!(x)){std::cerr<<key<<" line "<<__LINE__<<" "<<#x<<'\n';return 1;} } while(false)
int main(){
    namespace ex=ot::game::expansion;
    using S=ot::data::TrainSeries;
    using P=ex::PilotPower;
    int tested=0;
    for(const auto& c:ex::Pilots){
        if(!ex::coastRoute(c.route))continue;
        const std::string key=c.key;
        const bool back=key=="zx" || key=="zz",express=key=="zy" || key=="zz";
        ot::data::ResolvedPath path;
        path.id="p_b3_"+key;
        ot::rail::BranchTerrain line;
        line.load(path);
        COAST_CHECK(line.info==&c && line.profile && c.count==83 && c.length()==353475);
        const auto& land=ot::rail::cover(c.key);
        const auto at=[&](double m){return back?c.length()-m:m;};
        for(double m:{104900.,157900.,219400.,234500.,245400.,257500.,274600.,312600.})
            COAST_CHECK(land.wet(at(m)));
        COAST_CHECK(land.side(at(345000.),back?1:-1)=='w');
        bool nadachi=false,tsutsuishi=false;
        int bores=0;
        line.tunnels([&](ot::rail::RegionBore b){
            ++bores;
            nadachi|=b.contains(at(339500.));
            tsutsuishi|=b.contains(at(335425.)) && b.end-b.start==11353.;
        });
        COAST_CHECK(bores==5 && !nadachi && tsutsuishi);
        std::vector<std::string> names,sections;
        std::vector<P> changes;
        int previous=-1;
        bool found=false;
        for(int i=0;i<c.count;++i){
            const auto& s=c.stops[i];
            const auto& reference=ex::PilotZWStops[back?c.count-1-i:i];
            const std::string_view name=s.name;
            COAST_CHECK(name==reference.name && std::string_view(s.id)==reference.id);
            COAST_CHECK(std::abs((back?c.length()-s.m:s.m)-reference.m)<=25);
            const auto plan=line.station(i);
            if(name=="しきぶ"){
                found=true;
                COAST_CHECK(std::string_view(s.id)=="rc4_zw_shikibu");
                COAST_CHECK(plan.platforms==2 && plan.roads==2 && !plan.right);
                COAST_CHECK((s.arrive<0)==express);
            }
            if(name=="米原" || name=="直江津" || name=="金沢")COAST_CHECK(plan.platforms==3 && plan.roads==6);
            if(name=="近江塩津" || name=="福井" || name=="富山")COAST_CHECK(plan.platforms==2 && plan.roads==4);
            if(name=="武生" || name=="鯖江" || name=="糸魚川")COAST_CHECK(plan.platforms==2 && plan.roads==3 && plan.right==back);
            if(name=="直江津" || name=="加賀温泉" || name=="高岡" || name=="糸魚川" || name=="大聖寺"){
                const std::string_view target=name=="直江津"?"ほくほく線":name=="加賀温泉"?"北陸新幹線":
                    name=="高岡"?"万葉線":name=="糸魚川"?"大糸線":"ハピラインふくい線";
                const auto change=ot::game::connections(s.id,c.stops[c.count-1].id);
                bool ok=false;
                for(int k=0;k<change.count;++k)ok|=target==change.lines[k].name;
                COAST_CHECK(ok);
            }
            if(s.arrive>=0){
                names.emplace_back(s.name);
                COAST_CHECK(s.arrive>previous && s.depart>=s.arrive);
                previous=s.depart;
            }else COAST_CHECK(s.depart<0);
            if(i+1==c.count)continue;
            const auto& leg=ex::pilotLeg(c.route,s.m);
            COAST_CHECK(leg.start==s.m && leg.end==c.stops[i+1].m && leg.wired && !leg.single);
            const std::string op=ex::snowOperator(leg.section);
            if(sections.empty() || op!=sections.back())sections.push_back(op);
            if(changes.empty() || leg.supply!=changes.back())changes.push_back(leg.supply);
        }
        COAST_CHECK(found);
        std::vector<std::string> operators={"jr_west","hapi","ir","ainokaze","hisui"};
        std::vector<std::string> stops={"米原","長浜","敦賀","武生","鯖江","福井","芦原温泉","加賀温泉","小松","金沢","高岡","富山","魚津","糸魚川","直江津"};
        if(back){std::reverse(operators.begin(),operators.end());std::reverse(stops.begin(),stops.end());}
        COAST_CHECK(sections==operators);
        const std::vector<P> supply={P::DC1500,P::DC1500_to_AC20000_60Hz,P::AC20000_60Hz,P::AC20000_60Hz_to_DC1500,P::DC1500};
        COAST_CHECK(changes==supply);
        COAST_CHECK(express?names==stops:names.size()==83);
        int count=0;
        for(const auto& w:ex::Trials)if(w.route==c.route){
            ++count;
            COAST_CHECK(names.back()==w.destination);
            const auto series=ex::Drivers[w.model].series;
            const int limit=series==S::Series413 || series==S::Series475 || series==S::Series415_800?100:
                series==S::SeriesEF81_24?110:series==S::Series485 || series==S::Series489 || series==S::Series521_Hokuriku?120:130;
            ot::data::Service trip;
            ex::installBands(c,trip);
            ex::installCoastCap(trip,series);
            COAST_CHECK(trip.speedBands.size()==(limit==130?4u:1u));
            double end=0.,peak=0.;
            for(const auto& band:trip.speedBands){
                COAST_CHECK(band.startM==end && band.endM>band.startM);
                end=band.endM;
                peak=std::max(peak,band.limitMps*3.6);
            }
            COAST_CHECK(end==c.length() && std::abs(peak-limit)<.01);
        }
        COAST_CHECK(count>0);
        std::cout<<key<<" services "<<count<<" stations "<<c.count<<" calls "<<names.size()<<'\n';
        ++tested;
    }
    return tested==4?0:1;
}
