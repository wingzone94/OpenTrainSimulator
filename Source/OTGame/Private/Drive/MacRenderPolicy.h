#pragma once

namespace ot::mac {
// Only used by the Iris/Metal path. UE 4.27 may submit the command buffer
// at a restartable encoder boundary. This is not a hard per-frame draw cap.
inline constexpr int CommitOps=128;
inline constexpr int UploadBytes=32*1024*1024;

// A temporary cap on the unfocused local player window. Do not persist it,
// override a stricter limit or replace a later explicit change on resume.
struct BackgroundCap {
    static constexpr float Idle=5.f;
    float restore=-1.f;

    float onFocus(bool active,float current) {
        if(active) {
            const float resumed=restore>=0.f && current==Idle ? restore : current;
            restore=-1.f;
            return resumed;
        }
        if(restore<0.f && (current==0.f || current>Idle)) {
            restore=current;
            return Idle;
        }
        return current;
    }
};
}
