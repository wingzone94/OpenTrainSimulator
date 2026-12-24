#include "Drive/PadDevice.h"
#if !PLATFORM_MAC
// XInput pads keep working through the engine's own gamepad keys.
namespace ot::pad {
struct Device::Impl {};
Device::Device(const Bank& bank):touch(bank),impl(new Impl) {}
Device::~Device()=default;
Output Device::output() const { return Output::None; }
bool Device::triggers() const { return false; }
const Reading& Device::poll() { return last; }
void Device::feel(const Feel&,float) {}
void Device::rest() {}
}
#endif
