#pragma once
#include "HAL/Platform.h"
#include "SettingsPages.h"
// Extended brightness of the Mac display. Off unless the player asks for it.
namespace ot::hdr {
#if PLATFORM_MAC
void Prepare();          // once, before the first request
bool Offered();          // the display can go above ordinary white
void Request(bool On);
void Tick(void* Window); // keeps the layer in step with the swap chain
#else
inline void Prepare(){}
inline bool Offered(){return false;}
inline void Request(bool){}
inline void Tick(void*){}
#endif
// The display under the window, polled twice a second.
// Often: ten times a second, while the window changes its shape.
settings::Display Screen(void* Window,bool Often=false);
}
