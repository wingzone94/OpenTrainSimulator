// Non-rendering 60 Hz audit. Course maxima, target times and reached speeds
// are separate quantities. No measured railway speeds are inferred here.
#include "DepartureBoard.h"
#include "RouteRestrictions.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "RunSession.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace ot;
#define CHECK(test) do{if(!(test)){std::cerr<<"Failure "<<__LINE__<<" "<<#test<<std::endl;return 1;}}while(false)

static bool fill(std::shared_ptr<data::ScenarioBundle> pack,bool slice){
    std::ifstream file(std::string(OT_REPO_ROOT)+(slice?"/Data/Slice/kurihama_zushi_slice.json":"/Data/Routes/yokosuka_local.json"));
    std::ostringstream in;in<<file.rdbuf();
    std::vector<data::Diagnostic> messages;
    if(!file || !data::loadScenarioBundleFromJson(in.str(),*pack,messages))return false;
    if(!slice && (!game::appendTokyo(*pack) || !game::appendChiba(*pack) || !game::appendDown(*pack) ||
       !game::sotetsu::append(*pack) || !game::hapi::append(*pack) || !game::tokyu::append(*pack) ||
       !game::expansion::append(*pack)))return false;
    for(auto& trip:pack->services)if(!game::applyRestrictions(*pack,trip))return false;
    return data::validateScenarioBundle(*pack).ok;
}
struct Sample{
    double peak=0.,at=0.,excess=0.;
    int above=0;
    uint64_t ticks=0;
};
int main(int argc,char** argv){
    CHECK(argc==4);
    const int first=std::stoi(argv[1]),last=std::stoi(argv[2]);
    CHECK(first>=0 && first<=last && last<=game::expansion::Last);
    const std::string dir=argv[3];
    auto main=std::make_shared<data::ScenarioBundle>(),slice=std::make_shared<data::ScenarioBundle>();
    CHECK(fill(main,false) && fill(slice,true));
    game::DepartureBoard board;
    CHECK(board.read(*main,false) && board.read(*slice,true));
    std::ofstream bands(dir+"/speeds.csv"),stops(dir+"/stops.csv");
    CHECK(bands && stops);
    bands<<"slot,service,line,origin,terminus,from_m,to_m,limit_kmh,notice_m,max_kmh,peak_m,above_ticks,excess_kmh,samples\n";
    stops<<"slot,service,line,call,station,m,target_s,simulation_s,delta_s,error_m,tick\n";
    bands<<std::fixed<<std::setprecision(4);
    stops<<std::fixed<<std::setprecision(4);
    int count=0,bcount=0,total=0,reached=0;
    for(int k=first;k<=last;++k){
        const auto& d=board.services.at(board.rowFor(k));
        const auto& pack=k?main:slice;
        auto r=game::RunSession::start(pack,data::sha256Hex("schedule-check"),d.serviceId,"field-test");
        CHECK(r && r->setAutomatic(true));
        const auto& sim=r->state();const auto& tr=sim.service();
        const auto& path=sim.resolvedPath();
        const auto& s=sim.currentSnapshot();
        CHECK(tr.id==d.serviceId && tr.calls.size()>1);
        std::vector<Sample> observed(tr.speedBands.size());
        double prev=0.;
        for(const auto& b:tr.speedBands){
            CHECK(b.startM==prev && b.endM>b.startM && b.limitMps>0.);
            const double cap=b.limitMps*3.6;
            // Published maximum for each Uno section. Check both sides
            // independently when a continuous band crosses Chayamachi.
            if(tr.id.find("svc_b3_un_")==0){
                if(b.startM<14900.)CHECK(cap<=100.00001);
                if(b.endM>14900.)CHECK(cap<=95.00001);
            }
            if(k==game::expansion::AirportSlot)CHECK(cap<=120.00001);
            if(k==game::expansion::AbikoSlot)CHECK(cap<=110.00001);
            if(game::hapi::active(tr.id))CHECK(cap<110.);
            prev=b.endM;
        }
        CHECK(prev==path.totalLengthM);
        size_t i=0;
        while(s.phase!=sim::RunPhase::Completed){
            if(s.phase==sim::RunPhase::Failed || s.tick>1500000){
                std::cerr<<k<<" "<<tr.id<<" "<<s.tick<<" "<<s.pathM<<" "<<s.failReason<<std::endl;
                return 2;
            }
            while(i+1<tr.speedBands.size() && s.pathM>=tr.speedBands[i].endM)++i;
            const auto cap=tr.speedBands[i].limitMps;
            auto& rec=observed[i];
            ++rec.ticks;
            if(s.speedMps>rec.peak){rec.peak=s.speedMps;rec.at=s.pathM;}
            if(s.speedMps>cap+1.e-6){++rec.above;rec.excess=std::max(rec.excess,s.speedMps-cap);}
            CHECK(r->advance(sim::kFixedDt,{})==1);
        }
        CHECK(s.callIndex+1==tr.calls.size() && sim.stopRecords().size()==s.callIndex);
        for(const auto& rec:sim.stopRecords()){
            const auto& call=tr.calls[rec.callIndex];
            const double target=double(call.arrS-tr.calls.front().depS);
            const auto name=sim.nodeNames().at(call.nodeId);
            stops<<k<<","<<tr.id<<","<<d.corridor()<<","<<rec.callIndex<<","<<name<<","<<path.cumulativeM[call.vertex]
                 <<","<<target<<","<<rec.tick/60.<<","<<rec.tick/60.-target<<","<<rec.errorM<<","<<rec.tick<<"\n";
            ++count;
        }
        for(i=0;i<tr.speedBands.size();++i){
            const auto& band=tr.speedBands[i];
            const auto& rec=observed[i];
            CHECK(rec.ticks>0);
            bands<<k<<","<<tr.id<<","<<d.corridor()<<","<<d.origin<<","<<d.end<<","<<band.startM<<","<<band.endM
                 <<","<<band.limitMps*3.6<<",";
            if(band.noticeM)bands<<*band.noticeM;
            bands<<","<<rec.peak*3.6<<","<<rec.at<<","<<rec.above<<","<<rec.excess*3.6<<","<<rec.ticks<<"\n";
            if(rec.above>0)++reached;
            ++bcount;
        }
        stops.flush();bands.flush();
        CHECK(stops && bands);
        ++total;
        std::cout<<k<<" "<<tr.id<<" "<<s.tick<<" ticks, "<<sim.stopRecords().size()<<" arrivals"<<std::endl;
    }
    std::cout<<"COMPLETE "<<total<<" services, "<<count<<" stops, "<<bcount<<" bands, "<<reached<<" with overshoot."<<std::endl;
}
