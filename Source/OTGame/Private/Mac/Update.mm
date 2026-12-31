#import <Foundation/Foundation.h>

// Never block the game thread on a network request, extraction or user prompt.
bool OTOpenUpdater() {
    @autoreleasepool {
        static NSTask* Task = nil;
        if ([Task isRunning]) return true;
        NSURL* Bundle = [[NSBundle mainBundle] bundleURL];
        NSURL* Helper = [Bundle URLByAppendingPathComponent:@"Contents/Helpers/OTUpdate"];
        [Task release];
        Task = [[NSTask alloc] init];
        [Task setExecutableURL:Helper];
        NSError* Error = nil;
        return [Task launchAndReturnError:&Error];
    }
}
