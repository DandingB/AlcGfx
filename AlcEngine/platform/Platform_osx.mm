#import <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#include <Carbon/Carbon.h>
#include <thread>
#include <dirent.h>
#include "../application/Application.h"

#include "KeyCode_osx.h"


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

    Application::Get().Resize(frame.size.width * scale, frame.size.height * scale);
}   
@end



namespace Platform
{
    NSWindow* g_Window = nullptr;
    id appDelegate;

    void* GetPlatformWindow()
    {
        return g_Window;
    }

    void Initalize()
	{
        [NSApplication sharedApplication];

        appDelegate = [AppDelegate sharedDelegate];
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
    }

    void Run()
    {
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
    }

    uint32_t GetScreenWidth()
    {
        NSRect frame = [g_Window.contentView frame];
        CGFloat scale = [g_Window backingScaleFactor];
        CGFloat width = frame.size.width * scale;
        return (uint32_t)width;
    }

    uint32_t GetScreenHeight()
    {
        NSRect frame = [g_Window.contentView frame];
        CGFloat scale = [g_Window backingScaleFactor];
        CGFloat height = frame.size.height * scale;
        return (uint32_t)height;
    }

	void ShowCursor(bool show)
	{
        if (show)
            [NSCursor unhide];
        else
            [NSCursor hide];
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

    void SetKeyCallback(std::function<void(KeyState, InputCode)> callback)
	{
		// g_KeyCallback = callback;
	}

    std::vector<std::string> GetDirectoryFiles(std::string dir)
	{
		std::vector<std::string> filenames;

        DIR *d;
        struct dirent *dire;
        d = opendir(dir.c_str());

        if (d) {
            while ((dire = readdir(d)) != NULL) {
                filenames.push_back(dire->d_name);
            }
            closedir(d);
        }

		return filenames;
	}
}

int main(int argc, const char *argv[])
{
    return alc_main();
}