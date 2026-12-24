#pragma once
#include "TrafficPlan.h"
#include "Sim/OfunaProfile.h"

namespace ot::traffic {
// Additional, fictional mixed-era workings on an independent parallel road.
// The start distances are in the forward geographical path, including when
// the user drives south. They are independent of the time spent at a stop.
struct KanagawaTraffic {
    double ofuna=-1.,yokohama=-1.;
    bool down=false;
    explicit KanagawaTraffic(const data::ResolvedPath& path,bool south):down(south) {
        if(path.edgeIds.size()+1!=path.cumulativeM.size())return;
        for(size_t i=0;i<path.edgeIds.size();++i) {
            const auto& edge=path.edgeIds[i];
            const double start=path.cumulativeM[i];
            const double span=path.cumulativeM[i+1]-start;
            if((edge=="e_08a" && std::abs(span-1570.)<.01) ||
               (edge=="e_08" && std::abs(span-6000.)<.01))ofuna=start;
            // The all-stops geometry has continuous adjacent tracks. Older
            // through diagrams have only the first and last parallel sections.
            if((edge=="e_09a" && std::abs(span-3750.)<.01) ||
               (edge=="e_09" && std::abs(span-8000.)<.01))yokohama=start;
        }
    }
    enum class Zone { Ofuna, Keihin, Yokohama };
    struct Cue {Zone zone; int family; double meeting; float speed;};
    inline static constexpr Cue schedule[]={
        {Zone::Ofuna,Keihin209,278.,20.f},
        {Zone::Ofuna,KeihinWide,785.,21.5f},
        {Zone::Ofuna,Keihin233,1292.,23.f},
        {Zone::Yokohama,Yokohama205,348.,18.5f},
        {Zone::Yokohama,Yokohama233,1020.,21.f},
        {Zone::Keihin,KeihinWide,1705.,22.f},
        {Zone::Keihin,Keihin209,2368.,20.5f},
        {Zone::Keihin,Keihin233,7500.,23.5f}
    };
    bool usesTrack(double tile) const {
        // Include the length of the train, the approach and the offset of
        // the southbound stop marker. A tile need only intersect a range.
        const double a=tile-ofuna,b=tile-yokohama;
        return (ofuna>=0. && a+500.> -500. && a<2000.) ||
               (yokohama>=0. && ((b+500.> -500. && b<3000.) ||
                                (b+500.>7000. && b<8000.)));
    }
    Encounter train(double head) const {
        // Head is the track coordinate, not the saved position. The reverse
        // platform marker is 245 m behind the northbound train's reference.
        const double m=head+(down?60000.-sim::ofuna::DownOrigin:0.);
        for(const auto& cue:schedule) {
            const bool first=cue.zone==Zone::Ofuna;
            const double start=first?ofuna:yokohama;
            const double end=first?1570.:(cue.zone==Zone::Yokohama?1490.:8000.);
            const double x=m-start;
            if(start<0. || x<0. || x>=end)continue;
            // Southbound the consist reaches further back, so meet it later:
            // the second pair starts only 7000 m from Yokohama.
            const double meeting=cue.meeting+(down && cue.meeting>7000.?210.:0.);
            const float gap=float((meeting-x)*(down?-2.32:2.32));
            // Keep 200 m for async loading before the 480 m draw distance.
            // The shortest 507 m spacing leaves disjoint reservation windows.
            if(gap>680.f || gap+trainLength(cue.family)<-224.)continue;
            auto e=make(cue.family,2,gap,cue.speed);
            e.lateral=down?10.5f:14.5f;
            return e;
        }
        return {};
    }
};
} // namespace ot::traffic
