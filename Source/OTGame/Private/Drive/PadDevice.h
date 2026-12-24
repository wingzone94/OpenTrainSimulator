#pragma once
#include "PadFeel.h"
#include <memory>

namespace ot::pad {
// Buttons by position on the pad, except Confirm and Cancel, which follow the
// printed letters of a Nintendo pad (A on the right confirms).
enum class Key : uint8_t { South,East,West,North,Up,Down,Left,Right,L1,R1,L3,R3,Menu,Options,Confirm,Cancel,Count };
struct Reading {
    bool connected=false,digitalTriggers=false,nintendo=false;
    bool down[int(Key::Count)]={};
    float l2=0,r2=0,rightX=0,rightY=0;
};
enum class Output : uint8_t { None, Waveform, Engine };

// One controller, polled by the game thread. Devices are opened and written
// on a private queue. Elsewhere than on the Mac this is an empty stand-in and
// the engine's own gamepad keys stay in use.
class Device {
public:
    explicit Device(const Bank& bank);
    ~Device();
    Device(const Device&)=delete;
    Device& operator=(const Device&)=delete;
    const Reading& poll();
    void feel(const Feel& now,float dt);
    void rest(); // focus lost, menu open, application closing
    Synth& synth() { return touch; }
    Output output() const;
    bool triggers() const;
private:
    struct Impl;
    Synth touch;
    Reading last;
    std::unique_ptr<Impl> impl;
};
}
