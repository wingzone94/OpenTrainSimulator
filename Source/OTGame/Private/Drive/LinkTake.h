#pragma once

namespace ot::game::linktest {
// One fixed input trace for the picture and the non-realtime UE mixer.
// Times in the trace count 60 Hz physics steps, not GPU presents.
constexpr int firstFrame=18,readyFrame=32,powerFrame=42,steps=576;
constexpr int command(int t) {
    if(t==0 || t==6 || t==12)return 1;
    if(t==108 || t==114 || t==120 || t==504 || t==510 || t==516)return -1;
    return 0;
}
}
