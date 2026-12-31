#include "TrafficPlan.h"
#include "TrafficPose.h"
#include "PassingServices.h"
#include "Transfers.h"
#include <cstdlib>
#define assert(x) do { if(!(x)) { std::cerr<<"FAIL "<<#x<<" line "<<__LINE__<<"\n"; std::exit(1); } } while(false)
#include <iostream>
using namespace ot;
int main(){
  data::ResolvedPath p; p.edgeIds={"e_09a","e_09b","e_09c","e_09d"};p.vertexNodeIds={"yokohama","shin_kawasaki","musashi_kosugi","nishi_oi","shinagawa"};p.cumulativeM={0,3750,4960,6550,8000};p.totalLengthM=8000;
  for(bool down:{false,true})for(bool stop:{false,true}){
    auto path=p;if(down){std::reverse(path.vertexNodeIds.begin(),path.vertexNodeIds.end());path.cumulativeM={0,1450,3040,4250,8000};}
    data::Service svc;svc.calls={{0,path.vertexNodeIds[0],1000,1000},{4,path.vertexNodeIds[4],1500,1500}};
    if(stop)svc.calls.insert(svc.calls.begin()+1,{2,"musashi_kosugi",1250,1280});
    traffic::City city(p);double h=city.kosugi+324.;double t=traffic::timeAt(path,svc,traffic::journeyAt(path,h,down));
    auto a=traffic::cityTraffic(city,h,path,svc,uint64_t(t*60),down).local;
    auto b=traffic::cityTraffic(city,h,path,svc,uint64_t(t*60)+60,down).local;
    assert(a.family==traffic::Sotetsu && b.family==a.family);
    assert(std::abs(a.distance-b.distance-18.f)<.01);
    assert(a.direction==1 && a.yaw==0);
    std::cout<<"PASS "<<(down?"down":"up")<<" "<<(stop?"stop":"pass")<<" stationary-player advance\n";
  }
  data::ResolvedPath old;old.edgeIds={"e_09"};old.vertexNodeIds={"yokohama","shinagawa"};old.cumulativeM={0,8000};old.totalLengthM=8000;
  assert(traffic::City(old).active() && traffic::City(old).kosugi==4960.);
  assert(traffic::area(p,7300.)==traffic::Corridor::KeihinShinagawa);
  assert(traffic::area(old,7300.)==traffic::Corridor::KeihinShinagawa);
  for(int i=0;i<100;i++)assert(traffic::select(traffic::Corridor::KeihinShinagawa,i)==traffic::Keihin233);
  for(double x=-600;x<2250;x+=.5)assert(std::abs(traffic::City::deckZ(x+.5)-traffic::City::deckZ(x))<.02);
  for(auto id:{"so_yokohama","cc_hachioji","tm_osaka","sk_hazawa","tq_hiyoshi","un_okayama","hp_fukui","kt_omiya","od_shinjuku","jh_biwajima"})assert(game::connections(id,"").count>0);
  assert(game::connections("kinugasa","").count==0);
  assert(game::connections("tu_asano","").count==1);
  auto jr=game::connections("sk_musashikosugi","","svc_b3_ek_kawagoe_e233");
  bool yokosuka=false,own=false;
  for(int i=0;i<jr.count;++i){yokosuka|=std::string_view(jr.lines[i].name)=="横須賀線";own|=std::string_view(jr.lines[i].name)=="相鉄線直通";}
  assert(yokosuka && !own);
  auto page=game::transferPage(16,720);assert(page.total==4 && page.first==12 && page.limit==16);
  // All IDs marked as having a voice interchange must have a HUD entry.
  for(const auto& row:game::regionalTransfers)assert(game::connections(row.station,"").count>0);
  std::cout<<"PASS fleet, deck continuity and regional transfer samples\n";
}
