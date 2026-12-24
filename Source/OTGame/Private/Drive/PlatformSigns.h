#pragma once
// Where a station name board goes on a platform. Boards are printed on both
// faces, so one board serves both sides of an island. Metres; slab-relative.
namespace ot::game::nameboard {
// Canopy columns stand 5 m either side of a bay's centre, on the centreline.
inline constexpr float BayM=20.f,ColumnM=5.f,HalfBoardM=1.36f;
// The hangers reach into the ridge beam (4.70-4.94 m), not through the roof.
inline constexpr float HungZ=3.44f,StandingZ=2.415f,CeilingZ=3.48f;
// A refuge fence runs 2.97 m behind the centre of a single-faced platform.
inline constexpr float FenceM=2.97f,BackM=2.62f;
// A quarter turn lays the board along the rails; the printed right-hand arrow
// then points the way the stations are numbered, seen from either side.
inline constexpr float AlongTrack=270.f;
struct Spot {float across,z;bool hung;};
// faces: -1 / +1 for the one side with a track, 0 for an island.
inline constexpr Spot spot(int faces,bool roofed) {
    return roofed?Spot{0.f,HungZ,true}:Spot{faces?-faces*BackM:0.f,StandingZ,false};
}
// Every third bay, 60 m apart. A bay taken up by stairs hands on to the next.
inline constexpr bool hasBoard(int bay,int bays,int stairs=-1) {
    const auto wanted=[&](int k){return k>=0 && k<bays && (k%3==0 || (k==bays-1 && k%3==2 && stairs!=bays-3));};
    if(bay<0 || bay>=bays || bay==stairs)return false;
    return wanted(bay) || (stairs>=0 && bay==stairs+1 && wanted(stairs));
}
// The leading board stands ahead of the cab when no roof column is in the way.
inline constexpr float along(int bay,bool roofed,float ahead=6.5f) {
    return bay==0 && !roofed?ahead:0.f;
}
} // namespace ot::game::nameboard
