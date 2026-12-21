#include "AreaDiagram.h"
#include "DownService.h"
#include "RegionalDiagram.h"
#include "BranchServices.h"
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
    std::ofstream stream,links;
    if(argc>=2){stream.open(argv[1]);require(bool(stream),"cannot open output");}
    if(argc>=3){links.open(argv[2]);require(bool(links),"cannot write voice legs");links<<"service,order,from,to,last\n";}
    const bool dump=argc>=2;
    if(dump)stream<<"service,type,label,call,x,y,param1,param2,param3,active\n";
    int services=0,targets=0,regional=0,additions=0,priorTargets=0;
    for(std::string file:{"Slice/kurihama_zushi_slice","Routes/yokosuka_local","Routes/yokosuka_sobu_network"}){
        std::ifstream f(std::string(OT_REPO_ROOT)+"/Data/"+file+".json");
        std::stringstream json;json<<f.rdbuf();
        ot::data::ScenarioBundle pack;
        std::vector<ot::data::Diagnostic> diagnostics;
        require(ot::data::loadScenarioBundleFromJson(json.str(),pack,diagnostics),file);
        if(file=="Routes/yokosuka_local")
            require(ot::game::appendTokyo(pack) && ot::game::appendChiba(pack) && ot::game::appendDown(pack),"service extensions");
        if(file=="Routes/yokosuka_local"){
            using namespace ot::game;
            require(sotetsu::append(pack) && hapi::append(pack) && tokyu::append(pack) &&
                    expansion::append(pack),"all game services");
        }
        require(ot::data::validateScenarioBundle(pack).ok,file);
        for(const auto& service:pack.services){
            const auto& id=service.id;
            const area::Projection network(service.calls);
            if(argc>=3)for(size_t z=1;z<service.calls.size();++z)
                links<<id<<','<<z<<','<<service.calls[z-1].nodeId<<','<<service.calls[z].nodeId<<','<<int(z+1==service.calls.size())<<'\n';
            const area::Region diagram(id);
            const bool wide=diagram.covers(service.calls);
            require(wide || network.supports(),id+" not on map");
            const bool added=ot::game::expansion::working(id)!=nullptr;
            if(added)++additions;
            if(!added && !wide)priorTargets+=int(service.calls.size());
            std::set<int> calls;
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
                // The two Ashigara stations are unrelated. Both transfer
                // diagrams also show Fujisawa and Odawara in line order.
                const auto name=std::string_view(p.name);
                const bool repeats=wide && diagram.kind==area::Region::Gotemba &&
                    (name=="足柄" || name=="藤沢" || name=="小田原");
                if(repeats && !*p.id)require(n<0,"reference-only interchange is selectable");
                require(named.insert(p.name).second || repeats,id+" duplicate label "+p.name);
                require(n==network.call(p),id+" wrong state for "+p.name);
                if(n>=0){
                    require(size_t(n)<service.calls.size() && network.matches(p,service.calls[n].nodeId),id+" mismatched id");
                    require(calls.insert(n).second,id+" duplicate stop");
                } else require(!std::strlen(p.id) || std::none_of(service.calls.begin(),service.calls.end(),
                    [&](const auto& actual){return network.matches(p,actual.nodeId);}),id+" disabled call");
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
                if(std::strstr(str,"東西線")){++branches;require(std::strcmp(str,"東西線")==0,"branch name");}
                mark("caption",str,-1,x,y,0,0,0,false);
            };
            if(wide){
                diagram.draw(network,rail,place,tag);
                require(branches==0 && activeLines>=1 && lines>activeLines,id+" muted transfers");
                require(calls.size()==service.calls.size(),id+" some active stations are missing");
                require(int(named.size())>diagram.count,id+" no surrounding network");
                for(int i=0;i<diagram.count;++i)require(named.count(diagram.stop(i).name)==1,id+" missing physical station");
                if(id=="svc_hp_1023m") {
                    require(calls.size()==5 && activeLines==12,"Hapi rapid extras");
                    require(network.call(diagram.stop(1))<0 && network.call(diagram.stop(13))<0,"non-stop or out of run accessible");
                }
                if(ot::game::sotetsu::active(id))require(named.count("湘南台") && named.count("新横浜") && named.count("羽沢横浜国大"),"Sagami branches");
                auto includes=[&](std::initializer_list<const char*> nodes){
                    for(const char* s:nodes)require(named.count(s)==1,id+" missing "+s);
                };
                auto excludes=[&](std::initializer_list<const char*> nodes){
                    for(const char* s:nodes)require(!named.count(s),id+" unexpected "+s);
                };
                if(diagram.kind==area::Region::Sagami){
                    includes({"新横浜","新綱島","日吉","浦和美園","西高島平","小川町","和光市","渋谷","川越","八王子","高麗川",
                        "寄居","高崎","羽生","三峰口","新川崎","東京","品川","久里浜","大垣"});
                    excludes({"修善寺","甲府","福井","京都","成田空港"});
                }
                if(diagram.kind==area::Region::Gotemba){
                    includes({"東京","静岡","清水","東田子の浦","藤沢","小田原","国府津","新松田","松田","唐木田","新宿",
                        "片瀬江ノ島","代々木上原","北綾瀬","新御茶ノ水","修善寺","三島田町","伊東","網代","甲府","身延","富士宮"});
                    excludes({"箱根湯本","浜松","大垣","久里浜","伊豆急下田","大雄山","取手","横須賀"});
                    require(calls.size()==19,"Gotemba destinations");
                }
                if(diagram.kind==area::Region::Fukui || diagram.kind==area::Region::Uno){
                    includes({"大垣","近江塩津","米原","下関","神戸","新宮","和歌山市","名古屋","亀山","柘植","関",
                        "加茂","奈良","平城山","王寺","天王寺","JR難波"});
                    excludes({"小倉","門司","松阪","多気","尾鷲","岐阜","高山","松本","白馬"});
                }
                if(diagram.kind==area::Region::Fukui){
                    includes({"直江津","市振","大聖寺","富山","高岡","新高岡","宇奈月温泉","電鉄富山","南小谷","猪谷","新疋田","長野"});
                }
                if(diagram.kind==area::Region::Uno){
                    for(const char* stop:{"倉敷","広島","下関","神戸","山科","京都","米原","近江塩津","豊岡","松江","児島"})
                        require(named.count(stop)==1,"missing western network node");
                    require(!named.count("高松") && !named.count("東京") && calls.size()==15,"Uno selectable stations");
                }
                ++regional;++services;targets+=int(calls.size());
                std::cout<<"PASS regional "<<id<<" stations="<<diagram.count<<" enabled="<<calls.size()<<" grey="<<named.size()-calls.size()<<"\n";
                continue;
            }
            area::draw(network,rail,upright,dot,tag,place,flat);
            require(branches==1,"bad layout");
            require(named.count("中野")==0 && named.count("西船橋")==1 && named.count("原木中山")==0,"subway list");
            auto complete=[&](const auto& ps){for(auto p:ps)require(named.count(p.name)==1,id+" missing "+p.name);};
            complete(area::through);complete(area::local);complete(area::mainEast);
            complete(area::naritaEast);complete(area::abiko);complete(area::kashima);
            require(calls.size()==service.calls.size() && lines>activeLines && activeLines>0,id+" lost stops");
            require(network.call(area::local[9])<0,"reference selectable");
            if(id=="svc_b3_ab_narita"){
                require(network.call(area::abiko[9])==0 && network.call(area::through[34])==9 && activeLines==2,
                        "Abiko origin and Narita end");
            }else require(network.call(area::abiko[5])<0,"service on another line");
            if(id=="svc_b3_na_airport")require(network.throughCall(29)<0 && network.throughCall(36)==34 &&
                network.throughCall(37)==35,"airport pass and both terminal stops");
            if(service.id=="svc_chiba_e235")require(network.throughCall(28)==27 && network.throughCall(29)==-1,"Chiba terminus");
            if(service.id.substr(0,9)=="svc_down_")require(network.throughCall(1)==27 && network.throughCall(28)==0 && network.throughCall(29)==-1,"reverse service");
            targets+=int(calls.size());++services;
            std::cout<<"PASS "<<id<<" targets="<<calls.size()<<" inactive="<<named.size()-calls.size()<<" labels="<<named.size()<<"\n";
        }
    }
    require(services==23+34+2+13 && regional==34+2+11 && priorTargets==403 && additions==13,"service coverage");
    std::cout<<"PASS all "<<services<<" services and "<<targets<<" permitted destinations, single sheet\n";
}
