#include "AreaDiagram.h"
#include "AreaLabels.h"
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
#include <algorithm>
#include <cmath>
#include <vector>

namespace area=ot::game::area;
struct Seg {float a,b,c,d;bool active;};
static float reach(const Seg& s,float x,float y){
    const float u=s.c-s.a,v=s.d-s.b,n=u*u+v*v;
    const float t=n>0.f?std::min(1.f,std::max(0.f,((x-s.a)*u+(y-s.b)*v)/n)):0.f;
    return std::hypot(x-s.a-t*u,y-s.b-t*v);
}
// Touching ends or tees join. A short break in one vertical makes room for a caption.
static bool meets(const Seg& p,const Seg& q){
    if(reach(p,q.a,q.b)<3.f || reach(p,q.c,q.d)<3.f || reach(q,p.a,p.b)<3.f || reach(q,p.c,p.d)<3.f)return true;
    return p.a==p.c && q.a==q.c && p.a==q.a &&
        std::max(std::min(p.b,p.d),std::min(q.b,q.d))-std::min(std::max(p.b,p.d),std::max(q.b,q.d))<=23.f;
}
struct Spot {std::string name;float x,y;};
void require(bool ok,const std::string& reason);
// Ten units cover a marker placed on the corner of a rounded branch.
static void connected(const std::vector<Seg>& lines,const std::vector<Spot>& spots,const std::string& id){
    std::vector<char> seen(lines.size());
    std::vector<size_t> open;
    for(size_t i=0;i<lines.size();++i)if(lines[i].active){seen[i]=1;open.push_back(i);}
    while(!open.empty()){
        const size_t i=open.back();open.pop_back();
        for(size_t j=0;j<lines.size();++j)if(!seen[j] && meets(lines[i],lines[j])){seen[j]=1;open.push_back(j);}
    }
    for(size_t i=0;i<lines.size();++i)require(seen[i],id+" detached line at "+std::to_string(int(lines[i].a))+","+std::to_string(int(lines[i].b)));
    for(const auto& s:spots)require(std::any_of(lines.begin(),lines.end(),[&](const Seg& l){return reach(l,s.x,s.y)<10.f;}),id+" station off the lines "+s.name);
}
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
                    expansion::append(pack) && expansion::appendTrials(pack),"all game services");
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
            std::vector<Seg> segs;
            std::vector<Spot> spots;
            std::set<std::string> named;
            int branches=0,lines=0,activeLines=0;
            struct Word { std::string text; int pass; float x,y,size; bool vertical,below; };
            std::vector<Word> labels;
            area::LabelGrid dots;
            auto verifyType=[&](){
                if(wide && diagram.kind!=area::Region::Fukui && diagram.kind!=area::Region::Uno &&
                   diagram.kind!=area::Region::Gotemba)
                    labels.push_back({"周辺路線は主要駅を表示",2,1111,552,1.01f,false,false});
                for(float scale:{.5f,.667f,1.f,1.5f,2.f}){
                    auto grid=dots;
                    for(int pass:{2,0,1})for(const auto& word:labels)if(word.pass==pass){
                        int length=0;float units=0;
                        for(unsigned char c:word.text)if((c&192)!=128){
                            ++length;units+=c==' '?.35f:c<128?.65f:1.f;
                        }
                        const float em=std::max(6.f,std::round(9.6f*scale*word.size))*4.f/(3*scale);
                        const auto slot=word.vertical?
                            grid.vertical(word.x,word.y,std::max(13.4f*word.size,em+1),length,word.below):
                            grid.horizontal(word.x,word.y,em*units,em*1.5f);
                        require(slot.valid,id+" unplaced "+word.text+" scale "+std::to_string(scale));
                        for(size_t k=0;k+1<grid.taken.size();++k)
                            require(!grid.taken[k].intersects(slot.box),id+" overlap "+word.text);
                    }
                }
            };
            auto mark=[&](const char* type,const char* label,int call,float x,float y,float a,float b,float c,bool active){
                require(x>=14 && x<=1250 && y>=57 && y<=570,id+" beyond bounds: "+label);
                if(dump)stream<<id<<','<<type<<','<<label<<','<<call<<','<<x<<','<<y<<','<<a<<','<<b<<','<<c<<','<<int(active)<<'\n';
            };
            auto rail=[&](float x,float y,float tx,float ty,bool active=false,float width=4.f){
                ++lines;segs.push_back({x,y,tx,ty,active});
                if(active)++activeLines;
                require(tx>=14 && tx<=1250 && ty>=57 && ty<=570,"rail endpoint");
                mark("rail","",-1,x,y,tx,ty,width,active);
            };
            auto label=[&](const char* type,area::Point p,int n,float x,float y,float z,bool below,float dy){
                // The two Ashigara stations are unrelated. Both transfer
                // diagrams also show Fujisawa and Odawara in line order.
                const auto name=std::string_view(p.name);
                const bool flat=std::string_view(type)=="short";
                if(std::string_view(type)!="parallel")dots.marker(x,y);
                const bool split=flat && std::string_view(p.id)=="soga";
                labels.push_back({p.name,n>=0?0:1,x-(split?26.f:0.f),y+(split?0.f:dy),z,!flat,below});
                spots.push_back({p.name,x,y});
                const bool repeats=wide && diagram.kind==area::Region::Gotemba &&
                    (name=="足柄" || name=="藤沢" || name=="小田原");
                if(repeats && !*p.id)require(n<0,"reference-only interchange is selectable");
                // A full turn of the Yamanote begins and ends at the same station.
                const bool turn=wide && name=="大崎" && (id.find("_mo_")!=id.npos || id.find("_mi_")!=id.npos || id.find("_mr_")!=id.npos);
                require(named.insert(p.name).second || repeats || turn,id+" duplicate label "+p.name);
                require(n==network.call(p),id+" wrong state for "+p.name);
                if(n>=0){
                    require(size_t(n)<service.calls.size() && network.matches(p,service.calls[n].nodeId),id+" mismatched id");
                    require(calls.insert(n).second,id+" duplicate stop");
                } else require(!std::strlen(p.id) || std::none_of(service.calls.begin(),service.calls.end(),
                    [&](const auto& actual){return network.matches(p,actual.nodeId);}),id+" disabled call");
                mark(type,p.name,n,x,y,z,below?1:0,dy,n>=0);
            };
            auto dot=[&](int n,float x,float y){require(n<0,"local platform selectable");dots.marker(x,y);mark("dot","",n,x,y,0,0,0,false);};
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
                if(!wide && std::strstr(str,"東西線")){++branches;require(std::strcmp(str,"東西線")==0,"branch name");}
                labels.push_back({str,2,x,y,1.01f,false,false});
                mark("caption",str,-1,x,y,0,0,0,false);
            };
            if(wide){
                diagram.draw(network,rail,place,tag);
                connected(segs,spots,id);verifyType();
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
                    includes({"新横浜","新綱島","日吉","浦和美園","小川町","和光市","渋谷","川越","久里浜","湘南台"});
                    excludes({"西高島平","三峰口","高崎","八王子","大垣","名古屋","新川崎","修善寺","成田空港"});
                }
                if(diagram.kind==area::Region::Gotemba){
                    includes({"東京","静岡","藤沢","小田原","国府津","三島","沼津","松田"});
                    excludes({"新宿","新松田","片瀬江ノ島","唐木田","北綾瀬","修善寺","伊東","甲府","富士宮","浜松"});
                    require(calls.size()==19,"Gotemba destinations");
                }
                if(diagram.kind==area::Region::Fukui){
                    includes({"直江津","市振","大聖寺","富山","高岡","新高岡","宇奈月温泉","電鉄富山","南小谷","猪谷","新疋田","米原","長野"});
                    excludes({"大阪","下関","小浜","九頭竜湖","大垣","名古屋","JR難波","新宮","堅田"});
                }
                if(diagram.kind==area::Region::Uno){
                    includes({"姫路","東岡山","倉敷","福山","広島","児島"});
                    excludes({"京都","大阪","下関","松江","豊岡","名古屋","JR難波","新宮","高松","東京"});
                    require(calls.size()==15,"Uno selectable stations");
                }
                if(diagram.kind==area::Region::Shinetsu){
                    // Nine workings on one continuous sheet; only joining lines beside it.
                    includes({"上野","高崎","横川","軽井沢","篠ノ井","長野","妙高高原","直江津","糸魚川"});
                    excludes({"横浜","富山","新潟","小田原","名古屋"});
                    require(diagram.count==70,"Shin'etsu stations");
                }
                ++regional;++services;targets+=int(calls.size());
                std::cout<<"PASS regional "<<id<<" stations="<<diagram.count<<" enabled="<<calls.size()<<" grey="<<named.size()-calls.size()<<"\n";
                continue;
            }
            area::draw(network,rail,upright,dot,tag,place,flat);
            connected(segs,spots,id);verifyType();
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
    std::cout<<"counts "<<services<<" "<<regional<<" "<<priorTargets<<" "<<additions<<"\n";
    // In addition to the menu the network fixture contributes seven
    // scenario services. Count those separately from the 401 menu entries.
    require(services==ot::game::expansion::LastTrial+1+7 && regional==383 &&
            priorTargets==403 && additions==349,"service coverage");
    std::cout<<"PASS all "<<services<<" services and "<<targets<<" permitted destinations, single sheet\n";
}
