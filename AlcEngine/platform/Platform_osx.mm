#import <AppKit/AppKit.h>
#include <Carbon/Carbon.h>
#include <thread>
#include "../application/Application.h"

#include "KeyCode_osx.h"

static Application* g_App = nullptr;


@interface AppDelegate : NSObject <NSApplicationDelegate>
{
    bool terminated;
}
+ (AppDelegate*) sharedDelegate;
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender;
- (bool)applicationHasTerminated;
@end

@interface WindowDelegate : NSObject <NSWindowDelegate>
-(void)windowWillClose:(NSNotification *)notification;
@end


@implementation AppDelegate 
+ (AppDelegate*) sharedDelegate
{
    static AppDelegate* sharedDelegate = [AppDelegate new];
    return sharedDelegate;
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender
{
    terminated = true;
    return NSTerminateCancel;
}
- (bool)applicationHasTerminated
{
    return terminated;
}
@end

@implementation WindowDelegate
-(void)windowWillClose:(NSNotification *)notification
{
    [NSApp terminate:self];
}
-(void)windowDidResize:(NSNotification *)notification
{
    NSWindow* window = [notification object];
    NSRect frame = [window.contentView frame];
    float scale = [window backingScaleFactor];

    g_App->OnResize(frame.size.width * scale, frame.size.height * scale);
}   
@end



namespace Platform
{
    NSWindow* g_Window = nullptr;

    Application* GetApplication()
    {
        return g_App;
    }

    void* GetPlatformWindow()
    {
        return g_Window;
    }

    void Run(Application& app)
    {
        g_App = &app;

        [NSApplication sharedApplication];

        id appDelegate = [AppDelegate sharedDelegate];
        [NSApp setDelegate: appDelegate];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];

        id quitMenuItem = [NSMenuItem new];
        [quitMenuItem
            initWithTitle:@"Quit"
            action:@selector(terminate:)
            keyEquivalent:@"q"];

        id appMenu = [NSMenu new];
        [appMenu addItem:quitMenuItem];

        id appMenuItem = [NSMenuItem new];
        [appMenuItem setSubmenu:appMenu];

        id menubar = [[NSMenu new] autorelease];
        [menubar addItem:appMenuItem];
        [NSApp setMainMenu:menubar];
        
        NSRect frame = NSMakeRect(0, 0, 640, 480);

        g_Window = [[NSWindow alloc] initWithContentRect:frame
            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable
            backing:NSBackingStoreBuffered
            defer:NO];

        

        [g_Window center];
        [g_Window setDelegate: [WindowDelegate new]];

        [g_Window makeKeyAndOrderFront: NSApp];

        app.Initialize();
        std::thread t(Application::Run, std::ref(app));

        while (![appDelegate applicationHasTerminated]) 
        {
            
            @autoreleasepool 
            {
                NSEvent* event =    [NSApp 
                                    nextEventMatchingMask: NSEventMaskAny
                                    untilDate: [NSDate distantFuture]
                                    inMode: NSDefaultRunLoopMode
                                    dequeue: YES];
                if (event) 
                {
                    NSEventType eventType = [event type];
                    switch (eventType)
                    {
                        case NSEventTypeKeyDown:
                        {
                            printf("Down\n");
                            break;
                        }
                        case NSEventTypeKeyUp:
                        {
                            printf("Up\n");
                            break;
                        }
                        default:
                            break;
                    }

                    [NSApp sendEvent:event];
                }
                [NSApp updateWindows];
            }

        }

        app.Stop();
        t.join();
    }

    float GetScreenWidth()
    {
        NSRect frame = [g_Window.contentView frame];
        float scale = [g_Window backingScaleFactor];
        return frame.size.width * scale;
    }

    float GetScreenHeight()
    {
        NSRect frame = [g_Window.contentView frame];
        float scale = [g_Window backingScaleFactor];
        return frame.size.height * scale;
    }

    bool IsKeyPressed(InputCode keyCode)
    {
        uint16_t osxKeyCode = toMacInputCode(keyCode);
        unsigned char keyMap[16];
        GetKeys((BigEndianUInt32*) &keyMap);
        return (0 != ((keyMap[osxKeyCode >> 3] >> (osxKeyCode & 7)) & 1));
    }

    void GetMouseDelta(float& x, float& y)
    {
        int32_t deltaX, deltaY;
        CGGetLastMouseDelta(&deltaX, &deltaY);
        x = deltaX;
        y = deltaY;
    }
}