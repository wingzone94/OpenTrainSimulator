#include "Drive/SelectScenario.h"
#import <AppKit/AppKit.h>
bool OTLocal::Pick(std::string& Path) {
    __block NSString* Selected = nil;
    auto Show = ^{
        NSOpenPanel* Panel = [NSOpenPanel openPanel];
        Panel.allowsMultipleSelection = NO;
        Panel.canChooseDirectories = NO;
        Panel.resolvesAliases = NO;
        Panel.canChooseFiles = YES;
        if ([Panel runModal] == NSModalResponseOK && Panel.URL.isFileURL)
            Selected = [Panel.URL.path copy];
    };
    if ([NSThread isMainThread]) Show();
    else dispatch_sync(dispatch_get_main_queue(), Show);
    if (!Selected) return false;
    Path = [Selected UTF8String];
    [Selected release];
    return true;
}
