// Name boards: one per place, clear of columns, stairs, roof and platform edge.
#include "PlatformSigns.h"
#include <cmath>
#include <cstdio>
#include <vector>
int main() {
    namespace nb=ot::game::nameboard;
    int bad=0,seen=0;
    auto expect=[&](bool ok,const char* what,int a,int b){++seen;if(!ok){++bad;std::printf("FAIL %s %d/%d\n",what,a,b);}};
    for(int bays=3;bays<=18;++bays)for(int stairs=-1;stairs<bays-1;++stairs) {
        std::vector<int> at;
        for(int j=0;j<bays;++j)if(nb::hasBoard(j,bays,stairs))at.push_back(j);
        expect(!at.empty(),"has a board",bays,stairs);
        for(int j:at)expect(j!=stairs,"clear of stairs",j,stairs);
        for(size_t i=1;i<at.size();++i) {
            expect(at[i]-at[i-1]>=2,"40 m apart or more",at[i],at[i-1]);
            expect(at[i]-at[i-1]<=4,"no long gaps",at[i],at[i-1]);
        }
    }
    for(int faces:{-1,0,1})for(bool roofed:{false,true}) {
        const auto s=nb::spot(faces,roofed);
        expect(s.hung==roofed,"hung only under a roof",faces,roofed);
        // Yellow line 2.44 m out: a board on that side would block boarding.
        expect(faces*s.across<=0.f,"never on the boarding side",faces,roofed);
        expect(std::fabs(s.across)+.13f<nb::FenceM-.1f,"in front of the fence",faces,roofed);
        // Slab top 1.38 m; roof apex 5.029 m; anchors reach 1.42 m above.
        if(roofed) {
            expect(s.z-1.38f>=2.f,"head room",int(s.z*100),0);
            expect(s.z+1.42f>4.70f && s.z+1.42f<4.94f,"anchored in the beam",int(s.z*100),0);
        } else expect(std::fabs(s.z-1.066f-1.36f)<.05f,"posts meet the slab",int(s.z*100),0);
        for(int bay=0;bay<3;++bay) {
            const float x=nb::along(bay,roofed);
            expect(std::fabs(x)+nb::HalfBoardM<nb::BayM*.5f,"inside its bay",bay,roofed);
            if(roofed)expect(nb::ColumnM-std::fabs(x)>nb::HalfBoardM+.2f,"clear of columns",bay,roofed);
        }
    }
    std::printf("nameboards: %d checks, %d failed\n",seen,bad);
    return bad?1:0;
}
