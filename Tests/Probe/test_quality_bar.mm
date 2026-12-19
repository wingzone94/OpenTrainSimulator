// Build against the same MRC implementation used by UE. Does not read or
// alter Touch Bar system preferences, and never synthesizes system input.
#import <AppKit/AppKit.h>
#include "Drive/GraphicsSettings.h"
#include "Drive/QualityBar.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

static void pump() {
    NSDate* End=[NSDate dateWithTimeIntervalSinceNow:.15];
    while (End.timeIntervalSinceNow>0) {
        NSEvent* Event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:End
                                             inMode:NSDefaultRunLoopMode dequeue:YES];
        if (Event) [NSApp sendEvent:Event];
        [NSApp updateWindows];
    }
}
int main() {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp finishLaunching];
        auto makeWindow=[]() {
            NSWindow* Host=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,470,100)
                styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
            Host.releasedWhenClosed=NO;
            Host.title=@"OpenTrain Simulator  ·  Touch Bar";
            [Host center];
            return Host;
        };
        NSWindow* First=makeWindow();
        NSWindow* Second=makeWindow();
        NSTouchBar* Original=[[[NSTouchBar alloc] init] autorelease];
        First.touchBar=Original;
        [First makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
        pump();
        {
            FOTQualityBar Bar;
            Bar.Sync(First,0);
            pump();
            auto Item=(NSCustomTouchBarItem*)[First.touchBar itemForIdentifier:First.touchBar.principalItemIdentifier];
            auto Control=(NSSegmentedControl*)Item.view;
            assert(First.touchBar!=Original && Control.segmentCount==3);
            for (int i=0;i<3;++i)
                assert(([[Control labelForSegment:i] isEqual:@[@"スタンダード",@"ウルトラ",@"プライム"][i]]));
            for (int t=0;t<10 && !Item.isVisible;++t) pump();
            printf("bar_visible=%d active=%d width=%.1f\n",First.touchBar.isVisible,NSApp.isActive,Control.bounds.size.width);
            auto Start=Bar.Probe(First);
            printf("attached=%d key=%d item_visible=%d selected=%d\n",Start.Attached,Start.Key,Start.Visible,Start.Selected);
            assert(Start.Attached && Start.Key && Start.Selected==0);
            assert(Bar.Consume()==-1);
            for(int i:{1,2,0}) {
                assert(Bar.Probe(First,i).Sent && Bar.Consume()==i && Bar.Consume()==-1);
                Bar.Sync(First,i);
                pump();
                assert(First.touchBar!=Original && Bar.Probe(First).Selected==i);
            }
            Bar.Sync(First,2); // keyboard change
            pump();
            assert(Bar.Probe(First).Selected==2);
            Bar.Probe(First,1);
            Bar.Probe(First,0);
            assert(Bar.Consume()==0);
            Bar.Probe(First,2);
            Bar.Hide();
            pump();
            assert(First.touchBar==Original && Bar.Consume()==-1);
            Bar.Sync(First,1);
            Bar.Sync(Second,2);
            pump();
            assert(First.touchBar==Original && Bar.Probe(Second).Selected==2);
            Bar.Probe(Second,0);
            assert(Bar.Consume()==-1); // inactive window
            Second.touchBar=Original;
        }
        pump();
        assert(Second.touchBar==Original);
        [First close];[Second close];[First release];[Second release];
        puts("PASS 3 labels, native actions, keyboard sync, last tap, focus, replacement and teardown");
    }
}
