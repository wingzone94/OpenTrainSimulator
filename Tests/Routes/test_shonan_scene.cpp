#include "Alignment.h"
#include "BranchLand.h"
#include <cassert>
#include <iostream>
#include <set>
using namespace ot;
using namespace ot::rail;
BranchTerrain forKey(std::string key){
    BranchTerrain t;
    data::ResolvedPath p;p.id="p_b3_"+key;
    t.load(p);
    assert(t.info && t.profile && t.profile->size==t.info->length()/25+1);
    return t;
}
void pairTest(std::string a,std::string b){
    auto t=forKey(a),u=forKey(b);
    const auto& left=cover(a);const auto& right=cover(b);
    const int len=t.info->length();
    assert(len==u.info->length() && t.info->count==u.info->count && left.size*25==len && right.size==left.size);
    int n=0;std::set<std::pair<int,int>> spans;
    t.tunnels([&](RegionBore bore){spans.emplace(bore.start,bore.end);++n;});
    u.tunnels([&](RegionBore bore){assert(spans.erase({int(len-bore.end),int(len-bore.start)}));});
    assert(spans.empty());
    for(int j=0;j<t.info->count;++j){
        int k=t.info->count-1-j;
        assert(std::string(t.info->stops[j].name)==u.info->stops[k].name);
        assert(t.mark(j)==len-u.mark(k));
        assert(t.board(j)==u.board(k));
        if(t.board(j)==BranchTrack::NoStationPanel)std::cout<<" runtime board "<<t.info->stops[j].name;
        auto p=t.station(j);
        assert(p.platforms>=1 && p.roads>=2 && p.other<p.roads);
        assert(std::abs(t.opposite(t.mark(j))-p.tracks[p.other])<.001);
        for(int i=0;i<p.roads;++i)for(int h=0;h<p.platforms;++h)assert(std::abs(p.tracks[i]-p.slabs[h])>4.839);
        t.tunnels([&](RegionBore bore){assert(!bore.overlaps(t.mark(j)-400,t.mark(j)+400));});
    }
    for(const auto* road:{&t,&u}){
        const bool north=road==&u;
        int count=0;
        for(int j=0;j<road->info->count;++j){
            auto name=std::string_view(road->info->stops[j].name);
            if(name!="恵比寿" && name!="渋谷")continue;
            const auto station=road->station(j);
            assert(station.roads==4 && station.platforms==2);
            ++count;
        }
        assert(count==2);
        for(int i=0;i<=1600;i+=10){
            const int x=(a=="sa"?105500:113300)+i;
            const int m=north?len-x:x;
            assert(road->lane(m,!north,0)==1 && road->lane(m,!north,1)==1);
            assert(!road->lane(m,north,0) && !road->lane(m,!north,2));
            const double outer=road->neighbour(m,!north,1),inner=road->neighbour(m,!north,0);
            assert(std::abs(outer-inner)>3.99 && (north?inner< -3.99:inner>road->opposite(m)+3.99));
        }
    }
    double curve=0,grade=0;
    for(int m=0;m<len;m+=25){
        assert(t.heading(m)==u.heading(len-m) && t.level(m)==u.level(len-m));
        assert(t.relief(m,-1)==u.relief(len-m,1));
        assert(left.centre(m)==right.centre(len-m-25));
        for(int s:{-1,1})for(bool far:{true,false})assert(left.side(m,s,far)==right.side(len-m-25,-s,far));
        curve=std::max(curve,std::abs(t.heading(m+25)-t.heading(m)));
        grade=std::max(grade,std::abs(t.level(m+25)-t.level(m))/25.);
    }
    std::cout<<" "<<a<<"/"<<b<<" samples "<<t.profile->size<<" stops "<<t.info->count<<" tunnels "<<n<<" turn "<<curve<<" grade "<<grade<<"\n";
    assert(curve>0 && grade>0);
}
int main(){pairTest("sa","sb");pairTest("sc","se");}
