#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>
#import <Metal/Metal.h>
#include "HdrLayer.h"
#include <mutex>

// Cocoa side only: engine headers are not available to this file.
static CAMetalLayer* OTFindMetalLayer(NSView* View) {
    if([View.layer isKindOfClass:[CAMetalLayer class]])return (CAMetalLayer*)View.layer;
    for(NSView* Child in View.subviews) {
        CAMetalLayer* Found=OTFindMetalLayer(Child);
        if(Found)return Found;
    }
    return nil;
}
unsigned OTHalfFloatFormat() {return unsigned(MTLPixelFormatRGBA16Float);}
bool OTBrightDisplay() {
    __block bool Bright=false;
    if (@available(macOS 10.15,*)) {
        void (^Look)(void)=^{
            for(NSScreen* Screen in NSScreen.screens)
                if(Screen.maximumPotentialExtendedDynamicRangeColorComponentValue>1.05)Bright=true;
        };
        if([NSThread isMainThread])Look();else dispatch_sync(dispatch_get_main_queue(),Look);
    }
    return Bright;
}
void OTTuneHdrLayer(void* Window,bool On) {
    NSWindow* Host=(NSWindow*)Window;
    dispatch_async(dispatch_get_main_queue(),^{
        CAMetalLayer* Layer=OTFindMetalLayer(Host.contentView);
        if(!Layer)return;
        // The output may have more pixels, or another shape, than the window.
        Layer.contentsGravity=kCAGravityResizeAspect;
        if (@available(macOS 10.15,*)) {
            const bool Half=On && Layer.pixelFormat==MTLPixelFormatRGBA16Float;
            if(Half==(Layer.EDRMetadata!=nil))return;
            CGColorSpaceRef Space=Half?CGColorSpaceCreateWithName(kCGColorSpaceExtendedLinearSRGB):nullptr;
            Layer.colorspace=Space;
            if(Space)CGColorSpaceRelease(Space);
            // scRGB: 1.0 is 80 nits; the tone curve of the game ends at 1000.
            Layer.EDRMetadata=Half?[CAEDRMetadata HDR10MetadataWithMinLuminance:.005f maxLuminance:1000.f opticalOutputScale:80.f]:nil;
        }
    });
}

static std::mutex OTScreenLock;
static OTScreenState OTScreenNow={};
static bool OTScreenKnown=false;
void OTProbeScreen(void* Window) {
    NSWindow* Host=(NSWindow*)Window;
    dispatch_async(dispatch_get_main_queue(),^{
        NSScreen* Screen=Host.screen;
        if(!Screen)return;
        OTScreenState Next={};
        Next.id=[Screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
        Next.width=int(Screen.frame.size.width);Next.height=int(Screen.frame.size.height);
        const NSRect Room=[Host contentRectForFrameRect:Screen.visibleFrame];
        Next.roomW=int(Room.size.width);Next.roomH=int(Room.size.height);
        Next.scale=int(Screen.backingScaleFactor*100+.5);
        if (@available(macOS 12.0,*))Next.hertz=int(Screen.maximumFramesPerSecond);
        Next.screens=int(NSScreen.screens.count);
        const CAMetalLayer* Layer=OTFindMetalLayer(Host.contentView);
        Next.drawW=int(Layer.drawableSize.width);Next.drawH=int(Layer.drawableSize.height);
        Next.viewW=int(Host.contentView.frame.size.width);Next.viewH=int(Host.contentView.frame.size.height);
        std::lock_guard<std::mutex> Hold(OTScreenLock);
        OTScreenNow=Next;OTScreenKnown=true;
    });
}
bool OTScreenAnswer(OTScreenState& Out) {
    std::lock_guard<std::mutex> Hold(OTScreenLock);
    if(OTScreenKnown)Out=OTScreenNow;
    return OTScreenKnown;
}
