// Pure Objective-C++ (MRC, no UE headers) macOS 15+/26+ AppKit compatibility shim.
// UE 4.27.2's FSlateMacMenu::PostInitStartup calls [NSApp setMainMenu:] and related
// menu-bar APIs from FCocoaGameThread instead of the AppKit main thread, which triggers
// an NSInternalInconsistencyException on modern macOS. This shim marshals those public
// AppKit menu-bar calls onto the main thread without modifying the UE 4.27.2 engine.
#import <AppKit/AppKit.h>
#import <dispatch/dispatch.h>
#import <objc/runtime.h>

static void ot_runOnMainSync(dispatch_block_t block)
{
    if ([NSThread isMainThread])
    {
        block();
    }
    else
    {
        dispatch_sync(dispatch_get_main_queue(), block);
    }
}

static void ot_swizzle(Class cls, SEL origSel, SEL newSel)
{
    Method orig = class_getInstanceMethod(cls, origSel);
    Method repl = class_getInstanceMethod(cls, newSel);
    if (orig != nullptr && repl != nullptr)
    {
        method_exchangeImplementations(orig, repl);
    }
}

@interface NSApplication (OTMainThreadMenuCompat)
- (void)ot_setMainMenu:(NSMenu*)menu;
- (void)ot_setServicesMenu:(NSMenu*)menu;
- (void)ot_setWindowsMenu:(NSMenu*)menu;
@end

@implementation NSApplication (OTMainThreadMenuCompat)

+ (void)load
{
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        Class appCls = [NSApplication class];
        ot_swizzle(appCls, @selector(setMainMenu:), @selector(ot_setMainMenu:));
        ot_swizzle(appCls, @selector(setServicesMenu:), @selector(ot_setServicesMenu:));
        ot_swizzle(appCls, @selector(setWindowsMenu:), @selector(ot_setWindowsMenu:));
    });
}

- (void)ot_setMainMenu:(NSMenu*)menu
{
    ot_runOnMainSync(^{
        [self ot_setMainMenu:menu];
    });
}

- (void)ot_setServicesMenu:(NSMenu*)menu
{
    ot_runOnMainSync(^{
        [self ot_setServicesMenu:menu];
    });
}

- (void)ot_setWindowsMenu:(NSMenu*)menu
{
    ot_runOnMainSync(^{
        [self ot_setWindowsMenu:menu];
    });
}

@end

@interface NSMenu (OTMainThreadMenuCompat)
- (void)ot_addItem:(NSMenuItem*)newItem;
- (void)ot_insertItem:(NSMenuItem*)newItem atIndex:(NSInteger)index;
- (void)ot_removeItem:(NSMenuItem*)item;
- (void)ot_removeItemAtIndex:(NSInteger)index;
- (void)ot_removeAllItems;
@end

@implementation NSMenu (OTMainThreadMenuCompat)

+ (void)load
{
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        Class menuCls = [NSMenu class];
        ot_swizzle(menuCls, @selector(addItem:), @selector(ot_addItem:));
        ot_swizzle(menuCls, @selector(insertItem:atIndex:), @selector(ot_insertItem:atIndex:));
        ot_swizzle(menuCls, @selector(removeItem:), @selector(ot_removeItem:));
        ot_swizzle(menuCls, @selector(removeItemAtIndex:), @selector(ot_removeItemAtIndex:));
        ot_swizzle(menuCls, @selector(removeAllItems), @selector(ot_removeAllItems));
    });
}

- (void)ot_addItem:(NSMenuItem*)newItem
{
    ot_runOnMainSync(^{
        [self ot_addItem:newItem];
    });
}

- (void)ot_insertItem:(NSMenuItem*)newItem atIndex:(NSInteger)index
{
    ot_runOnMainSync(^{
        [self ot_insertItem:newItem atIndex:index];
    });
}

- (void)ot_removeItem:(NSMenuItem*)item
{
    ot_runOnMainSync(^{
        [self ot_removeItem:item];
    });
}

- (void)ot_removeItemAtIndex:(NSInteger)index
{
    ot_runOnMainSync(^{
        [self ot_removeItemAtIndex:index];
    });
}

- (void)ot_removeAllItems
{
    ot_runOnMainSync(^{
        [self ot_removeAllItems];
    });
}

@end
