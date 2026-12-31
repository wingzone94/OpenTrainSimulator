#pragma once
#include "Sim/OTSimTypes.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace ot::rail {
// A cab change, not Nihongi's backing movement. No mutable clock or save flag.
struct FujisawaTurn {
    bool active=false, outbound=false;
    double stopM=0., lengthM=0., cabCorrectionM=0.;
    std::size_t callIndex=0;
    std::uint64_t turnTick=0;

    template<class Run>
    static FujisawaTurn read(const Run& run){
        FujisawaTurn t;
        const auto& path=run.resolvedPath();
        if(path.id!="p_b3_x6" && path.id!="p_b3_x7")return t;
        const auto& calls=run.service().calls;
        const auto& s=run.currentSnapshot();
        for(std::size_t i=1;i+1<calls.size();++i){
            const auto& call=calls[i];
            if(call.nodeId!="oe_fujisawa" && call.nodeId!="of_fujisawa")continue;
            if(call.vertex<0 || std::size_t(call.vertex)>=path.cumulativeM.size() || !(s.totalLengthM>0.))return t;
            t.active=true;
            t.callIndex=i;
            t.stopM=path.cumulativeM[std::size_t(call.vertex)];
            t.lengthM=s.totalLengthM;
            const auto& records=run.stopRecords();
            if(s.callIndex<i || records.size()<i || records[i-1].callIndex!=i)return t;
            const auto& stop=records[i-1];
            const double planned=std::max(0.,double(call.depS-calls.front().depS)-30.);
            const auto due=std::uint64_t(std::llround(planned/sim::kFixedDt));
            t.turnTick=std::max(due,stop.tick+std::uint64_t(std::llround(3./sim::kFixedDt)));
            // Early manual departure must never drive beyond the buffer.
            const bool moved=s.pathM>t.stopM+stop.errorM+1.e-6;
            t.outbound=s.callIndex>i || s.tick>=t.turnTick || s.phase==sim::RunPhase::Running ||
                (s.phase==sim::RunPhase::Paused && (moved || s.speedMps>0.));
            if(t.outbound && s.callIndex==i){
                // The stop error changes sign at the other end. Keep the
                // consist rigid, then ease the small correction out on exit.
                const double error=s.phase==sim::RunPhase::Stopped?s.pathM-t.stopM:stop.errorM;
                const double f=std::clamp((s.pathM-t.stopM-error)/150.,0.,1.);
                t.cabCorrectionM=-2.*error*(1.-f*f*(3.-2.*f));
            }
            break;
        }
        return t;
    }

    double centreM()const{return stopM-.5*lengthM;}
    // Station tangent and level through the entire consist and both buffers.
    double stationWeight(double m)const{
        const double f=std::clamp((std::abs(m-centreM())-.5*lengthM-50.)/200.,0.,1.);
        return 1.-f*f*(3.-2.*f);
    }
};
}
