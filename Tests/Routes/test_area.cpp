#include "AreaDiagram.h"
#include "DownService.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <cstdlib>
#include <cstring>

namespace area=ot::game::area;
void require(bool ok,const std::string& reason){
    if(!ok){std::cerr<<"FAIL "<<reason<<std::endl;std::exit(1);}
}
int main(int argc,char** argv){
    std::ofstream stream;
    if(argc==2){stream.open(argv[1]);require(bool(stream),"cannot open output");}
    const bool dump=argc==2;
    if(dump)stream<<"service,type,label,call,x,y,param1,param2,param3,active\n";
    int services=0,targets=0;
    for(std::string file:{"Slice/kurihama_zushi_slice","Routes/yokosuka_local","Routes/yokosuka_sobu_network"}){
        std::ifstream f(std::string(OT_REPO_ROOT)+"/Data/"+file+".json");
        std::stringstream json;json<<f.rdbuf();
        ot::data::ScenarioBundle pack;
        std::vector<ot::data::Diagnostic> diagnostics;
        require(ot::data::loadScenarioBundleFromJson(json.str(),pack,diagnostics),file);
        if(file=="Routes/yokosuka_local")
            require(ot::game::appendTokyo(pack) && ot::game::appendChiba(pack) && ot::game::appendDown(pack),"service extensions");
        require(ot::data::validateScenarioBundle(pack).ok,file);
        for(const auto& service:pack.services){
            const auto& id=service.id;
            const area::Projection network(service.calls);
            require(network.supports(),id+" not on map");
            std::set<int> calls,jo,jb;
            std::set<std::string> named;
            int branches=0,lines=0,activeLines=0;
            auto mark=[&](const char* type,const char* label,int call,float x,float y,float a,float b,float c,bool active){
                require(x>=14 && x<=1250 && y>=57 && y<=570,id+" beyond bounds: "+label);
                if(dump)stream<<id<<','<<type<<','<<label<<','<<call<<','<<x<<','<<y<<','<<a<<','<<b<<','<<c<<','<<int(active)<<'\n';
            };
            auto rail=[&](float x,float y,float tx,float ty,bool active=false,float width=4.f){
                ++lines;
                if(active)++activeLines;
                require(tx>=14 && tx<=1250 && ty>=57 && ty<=570,"rail endpoint");
                mark("rail","",-1,x,y,tx,ty,width,active);
            };
            auto label=[&](const char* type,area::Point p,int n,float x,float y,float z,bool below,float dy){
                require(named.insert(p.name).second,id+" duplicate label "+p.name);
                require(n==network.call(p),id+" wrong state for "+p.name);
                if(n>=0){
                    require(size_t(n)<service.calls.size() && service.calls[n].nodeId==p.id,id+" mismatched id");
                    require(calls.insert(n).second,id+" duplicate stop");
                } else require(!std::strlen(p.id) || std::none_of(service.calls.begin(),service.calls.end(),
                    [&](const auto& actual){return actual.nodeId==p.id;}),id+" disabled call");
                mark(type,p.name,n,x,y,z,below?1:0,dy,n>=0);
            };
            auto dot=[&](int n,float x,float y){require(n<0,"local platform selectable");mark("dot","",n,x,y,0,0,0,false);};
            auto upright=[&](area::Point p,int n,float x,float y,float z,bool below=false){
                label("parallel",p,n,x,y,z,below,0);
            };
            auto place=[&](area::Point p,float x,float y,float z=1.10f,bool below=false){
                label("station",p,network.call(p),x,y,z,below,0);
            };
            auto flat=[&](area::Point p,float x,float y,float offset=-18.f){
                label("short",p,network.call(p),x,y,1.07f,false,offset);
            };
            auto tag=[&](const char* str,float x,float y){
                if(std::strstr(str,"東西線")){++branches;require(std::strstr(str,"T23")!=nullptr,"Tozai number");}
                mark("caption",str,-1,x,y,0,0,0,false);
            };
            auto badge=[&](int j,float x,float y){
                require(j>0 && j<=37 && jo.insert(j).second,"duplicate JO icon");
                int n=network.jo(j);
                mark("JO",ot::game::kStationNumbers[j-1].code.data(),n,x,y,0,0,0,n>=0);
            };
            auto local=[&](int j,float x,float y){
                require(j>=21 && j<=39 && jb.insert(j).second,"duplicate JB icon");
                mark("JB",("JB"+std::to_string(j)).c_str(),-1,x,y,0,0,0,false);
            };
            area::draw(network,rail,upright,dot,tag,badge,local,place,flat);
            require(jo.size()==37 && jb.size()==19 && branches==1,"bad layout");
            require(named.count("中野")==0 && named.count("西船橋")==1 && named.count("原木中山")==0,"subway list");
            auto complete=[&](const auto& ps){for(auto p:ps)require(named.count(p.name)==1,id+" missing "+p.name);};
            complete(area::through);complete(area::local);complete(area::mainEast);
            complete(area::naritaEast);complete(area::abiko);complete(area::kashima);
            require(calls.size()==service.calls.size() && lines>activeLines && activeLines>0,id+" lost stops");
            require(network.call(area::local[9])<0 && network.call(area::abiko[5])<0,"reference selectable");
            if(service.id=="svc_chiba_e235")require(network.jo(28)==27 && network.jo(29)==-1,"Chiba terminus");
            if(service.id.substr(0,9)=="svc_down_")require(network.jo(1)==27 && network.jo(28)==0 && network.jo(29)==-1,"reverse service");
            targets+=int(calls.size());++services;
            std::cout<<"PASS "<<id<<" targets="<<calls.size()<<" inactive="<<named.size()-calls.size()<<" labels="<<named.size()<<"\n";
        }
    }
    require(services==23 && targets==403,"service coverage");
    std::cout<<"PASS all "<<services<<" services and "<<targets<<" permitted destinations, single sheet\n";
}
