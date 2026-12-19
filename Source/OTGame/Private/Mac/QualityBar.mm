#include "Drive/QualityBar.h"
#include "Drive/GraphicsSettings.h"
#import <AppKit/AppKit.h>
#include <atomic>

static NSString* const OTQualityItemID=@"org.opentrainsimulator.graphics.quality";

static NSWindow* OTFindViewport(void* Handle) {
    // Compare identities on the main thread. A queued block must never message
    // a stale pointer after the UE viewport has closed or been replaced.
    for (NSWindow* Window in NSApp.windows) if ((void*)Window==Handle) return Window;
    return nil;
}

@interface OTQualityController : NSObject {
@public
    std::atomic<int> Pending;
@private
    NSWindow* Window;
    NSTouchBar* Previous;
    NSTouchBar* Bar;
    NSSegmentedControl* Picker;
}
- (void)attachTo:(NSWindow*)host;
- (void)selectIndex:(NSInteger)index;
- (void)detach;
@end

@implementation OTQualityController
- (void)attachTo:(NSWindow*)host {
    if (!host) return;
    Window=[host retain];
    Previous=[Window.touchBar retain];
    NSMutableArray* Labels=[NSMutableArray arrayWithCapacity:OTQualityCount];
    for (const auto& Mode:OTQualityModes)
        [Labels addObject:[NSString stringWithUTF8String:Mode.Label]];
    Picker=[NSSegmentedControl segmentedControlWithLabels:Labels trackingMode:NSSegmentSwitchTrackingSelectOne
                                                  target:self action:@selector(qualityChanged:)];
    Picker.accessibilityLabel=@"クオリティモード";
    for (int i=0;i<OTQualityCount;++i) [Picker setWidth:126 forSegment:i];
    NSCustomTouchBarItem* Item=[[NSCustomTouchBarItem alloc] initWithIdentifier:OTQualityItemID];
    Item.view=Picker;
    Bar=[[NSTouchBar alloc] init];
    Bar.templateItems=[NSSet setWithObject:Item];
    Bar.defaultItemIdentifiers=@[OTQualityItemID];
    Bar.principalItemIdentifier=OTQualityItemID;
    [Item release];
    Window.touchBar=Bar;
}
- (void)qualityChanged:(NSSegmentedControl*)sender {
    if (sender!=Picker || !Window.isKeyWindow || Window.touchBar!=Bar) return;
    const NSInteger Index=sender.selectedSegment;
    if (Index>=0 && Index<OTQualityCount) Pending.store(int(Index));
}
- (void)selectIndex:(NSInteger)index {
    if (Pending.load()<0) Picker.selectedSegment=index;
}
- (void)detach {
    Picker.target=nil;
    Picker=nil;
    if (Window.touchBar==Bar) Window.touchBar=Previous;
    [Previous release]; Previous=nil;
    [Bar release]; Bar=nil;
    [Window release]; Window=nil;
}
@end

void FOTQualityBar::Hide() {
    OTQualityController* Active=(OTQualityController*)Controller;
    if (!Active) return;
    // A copied block retains its Objective-C captures under UE4's MRC build.
    dispatch_async(dispatch_get_main_queue(), ^{ [Active detach]; });
    [Active release];
    Controller=nullptr;
    Host=nullptr;
    Selection=-1;
}

void FOTQualityBar::Sync(void* NativeWindow,int Index) {
    if (Host!=NativeWindow) Hide();
    if (!NativeWindow || Index==Selection || Index<0 || Index>=OTQualityCount) return;
    if (!Controller) {
        OTQualityController* NewController=[[OTQualityController alloc] init];
        NewController->Pending.store(-1);
        Controller=NewController;
        Host=NativeWindow;
        dispatch_async(dispatch_get_main_queue(), ^{ [NewController attachTo:OTFindViewport(NativeWindow)]; });
    }
    Selection=Index;
    OTQualityController* Active=(OTQualityController*)Controller;
    dispatch_async(dispatch_get_main_queue(), ^{ [Active selectIndex:Index]; });
}

int FOTQualityBar::Consume() {
    OTQualityController* Active=(OTQualityController*)Controller;
    return Active ? Active->Pending.exchange(-1) : -1;
}

FOTQualityBar::FProbe FOTQualityBar::Probe(void* NativeWindow,int Tap) const {
    __block FProbe Result;
    auto Inspect=^{
        NSWindow* Window=OTFindViewport(NativeWindow);
        Result.Key=Window.isKeyWindow;
        NSTouchBar* Bar=Window.touchBar;
        NSCustomTouchBarItem* Item=(NSCustomTouchBarItem*)[Bar itemForIdentifier:OTQualityItemID];
        if (![Item isKindOfClass:[NSCustomTouchBarItem class]] ||
            ![Item.view isKindOfClass:[NSSegmentedControl class]]) return;
        NSSegmentedControl* Control=(NSSegmentedControl*)Item.view;
        Result.Attached=Control.segmentCount==OTQualityCount;
        Result.Selected=int(Control.selectedSegment);
        Result.Visible=Item.isVisible;
        if (Tap>=0 && Tap<OTQualityCount) {
            Control.selectedSegment=Tap;
            Result.Sent=[Control sendAction:Control.action to:Control.target];
        }
    };
    if ([NSThread isMainThread]) Inspect(); else dispatch_sync(dispatch_get_main_queue(),Inspect);
    return Result;
}
