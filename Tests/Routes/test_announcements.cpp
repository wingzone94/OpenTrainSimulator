#undef NDEBUG
#include "Announcement.h"
#include "PointCall.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
using namespace ot::audio;
using List=std::vector<std::string>;
int main(int argc,char** argv) {
    // Every sentence that can be asked for is in the script, and the reverse.
    std::set<std::string> script,used;
    assert(argc==2);
    std::ifstream file(argv[1]);
    for(std::string line;std::getline(file,line);)if(line.rfind("Say",0)==0 && ((line.find("_Limit")==line.npos && line.find("_Signal_")==line.npos) || line.find("_Limited")!=line.npos))script.insert(line.substr(0,line.find(',')));
    assert(script.size()>1200);
    std::set<std::string> ids;
    for(const auto& s:stations) {
        assert(ids.insert(s.id).second && station(s.id)==&s);
        for(int mode=0;mode<3;++mode)for(bool last:{false,true})for(bool near:{false,true})for(double m:{300.,1500.,9000.})
            for(size_t call:{0u,1u,4u})for(const char* id:{"svc_chiba_e235","svc_b3_su_karuizawa_189","svc_b3_sd_ueno_189"}) {
                const auto list=talk(service(id),&s,call,last,near,m,mode);
                assert(!list.empty() && list.size()<=11);
                for(const auto& n:list) {
                    if(!script.count(n))std::cerr<<"not in the script: "<<n<<" at "<<s.id<<"\n";
                    assert(script.count(n) && (n[3]==voiceOf(mode,near) || (!mode && n[3]=='M')));used.insert(n);
                }
            }
        assert(talk(service("svc_chiba_e235"),&s,0,false,false,2000.,3).empty());
    }
    for(const auto& r:services) {
        assert(ids.insert(r.id).second && service(r.id)==&r);
        for(int mode:{1,2})for(const auto& n:talk(&r,station("nishi_oi"),0,false,false,9000.,mode)) {assert(script.count(n));used.insert(n);}
    }
    // Through trains are renamed where the next railway begins, and only there.
    int renamed=0;
    for(const auto& r:services)for(int mode:{1,2})for(const auto& part:r.later)if(part.call){
        const auto at=talk(&r,station("nishi_oi"),size_t(part.call),false,false,9000.,mode);
        const std::string name=std::string("Say")+at[0][3]+"_"+part.train;
        assert(std::count(at.begin(),at.end(),name)==1);++renamed;
        for(const auto& n:at){assert(script.count(n));used.insert(n);}
    }
    assert(renamed>=30);
    for(int mode:{1,2}){
        const auto* my=service("svc_b3_my_naoetsu_et127");
        const auto* kuro=station("se_kurohime");
        for(int i=0;i<3;i++){
            const auto special=talk(my,kuro,3,true,true,3400.,mode,true,true,true,i);
            assert(special.size()==3 && special[1].substr(5)=="Cut"+std::to_string(i));
            for(const auto& clip:special)used.insert(clip);
        }
        const auto introduction=talk(my,kuro,0,false,false,3400.,mode,true);
        const std::string solo=mode==1?"SayF_Solo":"SayM_Solo";
        assert(std::count(introduction.begin(),introduction.end(),solo)==1);
        used.insert(solo);
    }
    for(int mode:{1,2})for(const auto& r:services){
        for(const char* stop:{"sk_hazawa","sk_musashikosugi"}){
            const auto clips=talk(&r,station(stop),1,false,true,3000.,mode);
            for(const auto& clip:clips)used.insert(clip);
        }
    }
    const auto* trial=service("svc_b3_ek_ltd_rapid_12000");
    const auto* park=station("sk_todakoen");
    assert(trial && park);
    for(bool near:{false,true}){
        for(int mode:{0,1,2}){
            const std::string clip=std::string("Say")+voiceOf(mode,near)+"_Chime";
            assert(script.count(clip) && talk(trial,park,1,false,near,4000.,mode)==List{clip});
        }
        assert(talk(trial,park,1,false,near,4000.,3).empty());
    }
    const auto* kawagoe=service("svc_b3_ek_kawagoe_e233");
    const auto* ogawa=service("svc_b3_eo_ogawa_5050");
    assert(talk(kawagoe,station("sk_hazawa"),1,false,true,2000.,1).back()=="SayF_HazawaShin");
    assert(talk(ogawa,station("sk_hazawa"),1,false,true,2000.,1).back()=="SayF_HazawaJR");
    assert(talk(ogawa,station("sk_musashikosugi"),1,false,true,2000.,2).back()=="SayM_KosugiToyoko");
    assert(talk(kawagoe,station("sk_musashikosugi"),1,false,true,2000.,2).back()=="SayM_KosugiJR");
    // The driver's own calls belong to the cab, not to the announcements.
    for(const char* word:ot::game::PointCall::Words)assert(script.count(std::string("SayD_Point_")+word) && used.insert(std::string("SayD_Point_")+word).second);
    for(const auto& n:script)if(!used.count(n))std::cerr<<"unused "<<n<<std::endl;
    for(const auto& n:used)if(!script.count(n))std::cerr<<"missing "<<n<<std::endl;
    assert(used==script);
    const auto* oi=station("nishi_oi");
    assert(oi && !station("../nishi_oi") && !service("svc_none"));
    const auto full=talk(service("svc_chiba_e235"),oi,0,false,false,9000.,1);
    assert(full[0]=="SayF_Hail_east" && full[2]=="SayF_Next_nishi_oi" && full.back()=="SayF_Manner");
    assert((talk(service("svc_chiba_e235"),oi,1,false,false,3000.,2)==List{"SayM_Next_nishi_oi"}));
    // A short first leg keeps the next stop and drops the rest.
    assert((talk(service("svc_chiba_e235"),oi,0,false,false,300.,1)==List{"SayF_Next_nishi_oi"}));
    const auto stop=talk(service("svc_b3_su_karuizawa_189"),station("se_yokokawa"),6,false,true,3000.,0);
    assert(stop[0]=="SayM_Soon_se_yokokawa" && stop.back()=="SayM_Couple");
    const auto end=talk(service("svc_b3_un_uno_115"),station("un_uno"),12,true,true,3000.,1);
    assert(end[0]=="SayF_End_un_uno" && end.back()=="SayF_Thanks");
    const auto pass=talk(service("svc_b3_st_naoetsu_189"),station("se_karuizawa"),5,false,true,9000.,1);
    assert(pass.back()=="SayF_Uncouple");
    const auto down=talk(service("svc_b3_sd_ueno_189"),station("se_yokokawa"),0,false,false,11700.,0);
    assert(down[0]=="SayM_Bell" && down[1]=="SayM_Hail_east" && std::count(down.begin(),down.end(),"SayM_Descent")==1);
    assert(talk(service("svc_b3_sd_ueno_189"),station("se_yokokawa"),0,false,true,11700.,1).back()=="SayF_Release");
    const auto toki=talk(service("svc_b3_my_naoetsu_et127"),station("nishi_oi"),0,false,false,9000.,1);
    assert(toki[0]=="SayF_Chime" && toki[3]=="SayF_EachStop" && toki.back()!="SayF_Manner");
    // Timing of a cue: once, only while running, never after a seek past it.
    const auto *n=oi,*y=station("yokohama");
    Announcer a;
    assert(a.select(1,9,n,-.1) && a.pending());
    assert(!a.take(1,true,true,true) && !a.take(12,false,true,true) && !a.take(12,true,true,false));
    assert(a.take(15,true,true,true) && !a.take(16,true,true,true) && !a.select(1,9,n,16));
    assert(a.select(2,9,n,15) && !a.take(16,true,true,true));
    assert(a.select(3,9,n,0) && a.select(3,9,y,4) && !a.take(14,true,true,false));
    assert(a.select(3,10,y,0) && !a.take(20,true,false,true) && !a.take(21,true,true,true));
    assert(a.select(3,11,n,0) && !a.take(75,true,true,true));
    assert(a.select(4,10,nullptr,0) && !a.take(12,true,true,true));
    const double at=approachAt(1600.);
    assert(at==1065.);
    assert(a.select(5,1,n,0,0,at,1508.) && !a.take(at-1,true,true,true) && !a.take(at+4,true,true,false));
    assert(a.take(at+13,true,true,true) && a.select(5,1,n,at+25,3,at,1508.) && !a.pending());
    std::cout<<"PASS "<<script.size()<<" sentences, "<<std::size(stations)<<" stations, "<<std::size(services)<<" services\n";
}
