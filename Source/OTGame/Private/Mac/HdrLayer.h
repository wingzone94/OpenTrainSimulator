#pragma once
unsigned OTHalfFloatFormat();
bool OTBrightDisplay();
void OTTuneHdrLayer(void* Window,bool On);
struct OTScreenState {unsigned id;int width,height,roomW,roomH,scale,hertz,screens,drawW,drawH,viewW,viewH;};
// Asks AppKit on its own thread; the answer arrives a moment later.
void OTProbeScreen(void* Window);
bool OTScreenAnswer(OTScreenState& Out);
