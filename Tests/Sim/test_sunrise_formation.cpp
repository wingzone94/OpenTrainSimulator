#include "BranchMeets.h"
#include "ConsistDatums.h"
#include "PassingStock.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace ex=ot::game::expansion;
namespace tr=ot::traffic;
using Series=ot::data::TrainSeries;
using Pass=ex::Passing;
using namespace ot::game;

// Print the actual model placements to stdout for the static FBX inspection.
// Positions are measured back from the leading coupling plane in metres.
int main(){
    int failures=0;
    const int model=ex::stock(Series::Series285);
    const char* west[]={"End","Mid","Pan","Deluxe","Nobi","Mid","Rear"};
    std::cout<<"slot,tokyo_first,index,unit_car,mesh,pitch_m,centre_m,axis,door_m\n"
             <<std::fixed<<std::setprecision(5);
    for(std::string_view slot:{"drive-285","branch-285","meet-285"})for(bool tokyo:{false,true}){
        const bool drive=slot=="drive-285",meet=slot=="meet-285";
        const int count=meet?14:7;
        // Only the Tokyo-bound branch visitor is scheduled. The other is a fixture.
        const Pass visitor{tokyo?ex::Route::TokaidoEast:ex::Route::SanyoHimeji,-1,model,94500};
        std::vector<ot::data::PhysicalCar> physical(7);
        for(int i=0;i<7;++i){
            auto& c=physical[i];
            c.series=Series::Series285;
            c.unitNumber=tokyo?i+1:7-i;
            c.reversed=tokyo;
        }
        const auto train=renderConsist(physical);
        double cursor=0.;
        for(int i=0;i<count;++i){
            const int j=i%7,n=tokyo?7-j:j+1;
            const bool cab=j==0 || j==6;
            auto check=[&](bool ok,const char* reason){
                if(!ok){
                    std::cerr<<slot<<" tokyo="<<tokyo<<" i="<<i<<" "<<reason<<'\n';
                    ++failures;
                }
            };
            const char* expected=i==0?"End":i+1==count?"Rear":cab?"Idle":west[n-1];
            const auto& car=train[j];
            const auto& geometry=car.layout.geometry();
            double pitch=geometry.pitch,centre=-car.centre,door=-car.door(0);
            bool reverse=car.layout.reverse;
            const char* mesh=j==0?"End":j==6?"Rear":ex::sunriseCoach(j,tokyo);
            if(meet){
                const auto part=tr::piece(tr::Sunrise,i,tokyo);
                mesh=tr::PieceNames[part];
                pitch=tr::carPitchM(tr::Sunrise,i);
                centre=tr::carCentre(tr::Sunrise,i);
                reverse=tr::role(tr::Sunrise,i)==tr::Rear || tr::reverseSleeperCoach(tr::Sunrise,i,tokyo);
                const auto& item=tr::Newer[tr::Sunrise];
                door=centre+(reverse?1.:-1.)*(cab?item.end:item.mid).doors[0]*pitch/20.;
                check(!tr::reverseSleeperCoach(tr::Sunrise,i,tokyo,true),"legacy orientation");
                check(!tr::reverseSleeperCoach(tr::Tokai,i,tokyo),"unrelated family");
            }else if(!drive){
                const auto part=visitor.part(i);
                mesh=part==Pass::Front?"End":part==Pass::Tail?"Rear":part==Pass::Power?"Pan":
                     part==Pass::DoubleDeck?visitor.doubleDeckRole():
                     part==Pass::SparePower?visitor.extraPowerRole():part==Pass::Middle?"Mid":"?";
                pitch=visitor.pitch(i);
                centre=cursor+.5*pitch;
                reverse=part==Pass::Tail || visitor.reverseSleeperCoach(i);
                door=centre+(reverse?1.:-1.)*BranchGeometry[model][cab?0:1].doors[0];
                check(!visitor.reverseSleeperCoach(i,true),"legacy visitor");
            }else{
                check(car.layout.collector==(n==3 || n==5),"power car");
            }
            check(std::string_view(mesh)==expected,"wrong role or lamps");
            check(std::abs(pitch-(cab?21.67:21.30))<.00001,"pitch");
            check(std::abs(centre-.5*pitch-cursor)<.00005,"coupling plane");
            // The lounge and the end singles are on the Tokyo end (+X).
            // Only car 1 has its door on the Tokyo side of its centre.
            const double westOffset=(n==1?1.:-1.)*(cab?6.7177:8.4135);
            check(std::abs((door-centre)*(tokyo?-1.:1.)-westOffset)<.00005,"door reversed");
            check(std::abs(door-i/7*149.84+car.door(0))<.00005,"drive / traffic door mismatch");
            check(reverse==(cab?j==6:!tokyo),"body orientation");
            cursor+=pitch;
            check(std::abs(cursor-(i+1)*21.3-.37*((i/7)*2+1+(j==6)))<.00005,"coupler spacing");
            std::cout<<slot<<','<<tokyo<<','<<i<<','<<n<<','<<mesh<<','<<pitch<<','
                     <<centre<<','<<(reverse?-1:1)<<','<<door<<'\n';
        }
    }
    return failures?1:0;
}
