#include "HdrOutput.h"
#if PLATFORM_MAC
#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "RHI.h"
#include "../Mac/HdrLayer.h"

// The engine asks for BGR10_XR, which only Apple GPUs can present: on an Intel
// or AMD Mac the layer raises an exception. Use half floats instead, tell the
// layer that they are linear, and let macOS map 1000 nits to the real screen.
namespace {
bool Wanted=false,Ready=false,Bright=false;
double NextLook=0.;
}
void ot::hdr::Prepare() {
    if(Ready || !GRHISupportsHDROutput)return;
    auto& Format=GPixelFormats[PF_PLATFORM_HDR_0];
    Format.PlatformFormat=OTHalfFloatFormat();
    Format.BlockBytes=8;Format.NumComponents=4;Format.Supported=true;
    Bright=OTBrightDisplay();
    Ready=true;
}
bool ot::hdr::Offered() {return Ready && Bright;}
void ot::hdr::Request(bool On) {
    if(On && !Ready)return;
    Wanted=On;NextLook=0.;
    const auto Put=[](const TCHAR* Name,int32 Value){
        if(auto* Variable=IConsoleManager::Get().FindConsoleVariable(Name))Variable->Set(Value,ECVF_SetByCode);};
    Put(TEXT("r.HDR.Display.OutputDevice"),On?5:0);
    Put(TEXT("r.HDR.Display.ColorGamut"),0);
    Put(TEXT("r.HDR.EnableHDROutput"),On?1:0);
}
void ot::hdr::Tick(void* Window) {
    const double Now=FPlatformTime::Seconds();
    if(!Window || Now<NextLook)return;
    NextLook=Now+.5;
    OTTuneHdrLayer(Window,Wanted && Ready);
}
ot::settings::Display ot::hdr::Screen(void* Window,bool Often) {
    static double Next=0.;
    const double Now=FPlatformTime::Seconds();
    if(Often)Next=FMath::Min(Next,Now+.1);
    if(Window && Now>=Next) {Next=Now+(Often?.1:.5);OTProbeScreen(Window);}
    settings::Display Out;
    OTScreenState State;
    if(OTScreenAnswer(State)) {
        Out.id=State.id;Out.width=State.width;Out.height=State.height;Out.roomW=State.roomW;Out.roomH=State.roomH;
        Out.scale=State.scale;Out.hertz=State.hertz;Out.screens=State.screens;Out.drawW=State.drawW;Out.drawH=State.drawH;
    }
    return Out;
}
#else
ot::settings::Display ot::hdr::Screen(void*,bool) {return {};}
#endif
