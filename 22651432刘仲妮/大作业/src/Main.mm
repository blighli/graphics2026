#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#import "Bridge.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;
namespace {
std::unique_ptr<town::Bridge> engine;
bool test = false, ready = false;
fs::path root, out;
NSString* ns(const fs::path& file) {
    return [NSString stringWithUTF8String:file.c_str()];
}
void tickLoop(double duration) {
    NSDate* end = [NSDate dateWithTimeIntervalSinceNow:duration];
    do {
        @autoreleasepool {
            [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.005]];
        }
    } while (end.timeIntervalSinceNow > 0);
}
} // namespace
@interface Desktop
    : NSObject <NSApplicationDelegate, NSWindowDelegate, WebFrameLoadDelegate, WebPolicyDelegate>
@property(strong) WebView* view;
@property(strong) NSWindow* window;
@property(strong) NSTimer* timer;
@property(strong) JSContext* js;
@property(strong) JSValue* frame;
- (void)load:(NSSize)size;
- (void)advance;
- (void)capture:(NSString*)file;
@end
@implementation Desktop
- (void)load:(NSSize)size {
    NSRect bounds = NSMakeRect(0, 0, size.width, size.height);
    _view = [[WebView alloc] initWithFrame:bounds frameName:nil groupName:@"Town16Local"];
    _view.frameLoadDelegate = self;
    _view.policyDelegate = self;
    _view.preferences.javaScriptCanOpenWindowsAutomatically = NO;
    _view.preferences.plugInsEnabled = NO;
    _view.maintainsBackForwardList = NO;
    _view.mainFrame.frameView.allowsScrolling = NO;
    if (!test) {
        _window = [[NSWindow alloc]
            initWithContentRect:bounds
                      styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                 NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable)
                        backing:NSBackingStoreBuffered
                          defer:NO];
        _window.title = @"十六小镇 · MBTI Town";
        _window.delegate = self;
        _window.contentMinSize = NSMakeSize(760, 530);
        _window.releasedWhenClosed = NO;
        [_window center];
        _window.contentView = _view;
        [_window makeKeyAndOrderFront:nil];
        [_window makeFirstResponder:_view.mainFrame.frameView.documentView];
    }
    NSURL* url = [NSURL fileURLWithPath:ns(root / "game" / "index.html")];
    [_view.mainFrame loadRequest:[NSURLRequest requestWithURL:url]];
}
- (void)webView:(WebView*)v
    decidePolicyForNavigationAction:(NSDictionary*)action
                            request:(NSURLRequest*)request
                              frame:(WebFrame*)frame
                   decisionListener:(id<WebPolicyDecisionListener>)listener {
    if (request.URL.fileURL && [request.URL.path isEqual:ns(root / "game" / "index.html")] &&
        frame == v.mainFrame)
        [listener use];
    else
        [listener ignore];
}
- (void)webView:(WebView*)v didClearWindowObject:(WebScriptObject*)obj forFrame:(WebFrame*)frame {
    if (frame != v.mainFrame)
        return;
    _js = frame.javaScriptContext;
    engine->bind(_js);
    _js.exceptionHandler = ^(JSContext* c, JSValue* err) {
      engine->failures++;
      NSLog(@"Script error %@\n%@", err, err[@"stack"]);
    };
}
- (void)webView:(WebView*)v didFailLoadWithError:(NSError*)e forFrame:(WebFrame*)frame {
    NSLog(@"Loading failed %@", e);
}
- (void)webView:(WebView*)v didFinishLoadForFrame:(WebFrame*)frame {
    if (frame != v.mainFrame)
        return;
    _frame = _js[@"townFrame"];
    if (!_frame || _frame.isUndefined) {
        NSLog(@"Scene did not start");
        engine->failures++;
        return;
    }
    ready = true;
    if (!test) {
        [_window makeFirstResponder:_view.mainFrame.frameView.documentView];
        _timer = [NSTimer timerWithTimeInterval:1. / 60
                                         target:self
                                       selector:@selector(step:)
                                       userInfo:nil
                                        repeats:YES];
        [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
        [self advance];
    }
}
- (void)advance {
    [_frame callWithArguments:@[]];
}
- (void)step:(NSTimer*)timer {
    if (!_window.isMiniaturized && (_window.occlusionState & NSWindowOcclusionStateVisible))
        [self advance];
}
- (void)capture:(NSString*)file {
    NSRect rect = _view.bounds;
    [_view layoutSubtreeIfNeeded];
    NSBitmapImageRep* rep = [_view bitmapImageRepForCachingDisplayInRect:rect];
    [_view cacheDisplayInRect:rect toBitmapImageRep:rep];
    NSData* data = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if (![data writeToFile:[ns(out) stringByAppendingPathComponent:file] atomically:YES])
        engine->failures++;
}
- (void)applicationDidFinishLaunching:(NSNotification*)n {
    NSRect screen = NSScreen.mainScreen.visibleFrame;
    [self
        load:NSMakeSize(std::min(1344., screen.size.width * .9), std::min(840., screen.size.height * .88))];
}
- (void)applicationWillResignActive:(NSNotification*)n {
    if (ready)
        [_js evaluateScript:@"townSuspend()"];
}
- (void)applicationWillTerminate:(NSNotification*)n {
    [_timer invalidate];
    if (ready)
        [_js evaluateScript:@"townSuspend()"];
    [_view close];
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app {
    return YES;
}
@end
static void installMenu() {
    NSMenu* menu = [NSMenu new];
    for (NSString* name in @[ @"十六小镇", @"编辑", @"窗口" ]) {
        NSMenu* sub = [[NSMenu alloc] initWithTitle:name];
        NSMenuItem* item = [NSMenuItem new];
        [menu addItem:item];
        item.submenu = sub;
        if ([name isEqual:@"十六小镇"]) {
            [sub addItemWithTitle:@"关于十六小镇"
                           action:@selector(orderFrontStandardAboutPanel:)
                    keyEquivalent:@""];
            [sub addItem:NSMenuItem.separatorItem];
            [sub addItemWithTitle:@"隐藏十六小镇" action:@selector(hide:) keyEquivalent:@"h"];
            [sub addItemWithTitle:@"退出十六小镇" action:@selector(terminate:) keyEquivalent:@"q"];
        } else if ([name isEqual:@"编辑"]) {
            [sub addItemWithTitle:@"撤销" action:@selector(undo:) keyEquivalent:@"z"];
            [sub addItemWithTitle:@"剪切" action:@selector(cut:) keyEquivalent:@"x"];
            [sub addItemWithTitle:@"复制" action:@selector(copy:) keyEquivalent:@"c"];
            [sub addItemWithTitle:@"粘贴" action:@selector(paste:) keyEquivalent:@"v"];
            [sub addItemWithTitle:@"全选" action:@selector(selectAll:) keyEquivalent:@"a"];
        } else {
            [sub addItemWithTitle:@"最小化" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
            [sub addItemWithTitle:@"关闭窗口" action:@selector(performClose:) keyEquivalent:@"w"];
            [sub addItemWithTitle:@"切换全屏" action:@selector(toggleFullScreen:) keyEquivalent:@"f"]
                .keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;
        }
    }
    NSApp.mainMenu = menu;
}
static int verify(Desktop* app, NSString* cases) {
    [app load:NSMakeSize(1120, 700)];
    for (int k = 0; k < 1200 && !ready && !engine->failures; k++)
        tickLoop(.01);
    if (!ready)
        return 2;
    JSContext* ctx = app.js;
    [app advance];
    tickLoop(.07);
    [app capture:@"00-home.png"];
    if (cases) {
        NSMutableDictionary* files = [NSMutableDictionary dictionary];
        for (auto& entry : fs::directory_iterator(root / "game" / "src")) {
            if (entry.path().extension() == ".js")
                files[ns(entry.path().filename())] = [NSString stringWithContentsOfFile:ns(entry.path())
                                                                               encoding:NSUTF8StringEncoding
                                                                                  error:nil];
        }
        ctx[@"testFiles"] = files;
        NSString* code = [NSString stringWithContentsOfFile:cases encoding:NSUTF8StringEncoding error:nil];
        if (!code)
            return 4;
        JSValue* steps = [ctx evaluateScript:code];
        int n = [steps[@"length"] toInt32];
        if (n < 1 || n > 2000)
            return 5;
        for (int i = 0; i < n && !engine->failures; i++) {
            @autoreleasepool {
                JSValue* step = steps[i];
                NSString* file = [step[@"name"] toString];
                fprintf(stderr, "[%d/%d] %s\n", i + 1, n, file.UTF8String);
                [step[@"run"] callWithArguments:@[]];
                int ticks = std::max(1, [step[@"ticks"] toInt32]);
                for (int k = 0; k < ticks && !engine->failures; k++)
                    [app advance];
                tickLoop(std::max(.01, [step[@"delay"] toDouble]));
                if (!step[@"check"].isUndefined)
                    [step[@"check"] callWithArguments:@[]];
                if ([file hasSuffix:@".png"] && [file isEqual:file.lastPathComponent])
                    [app capture:file];
            }
        }
    }
    fprintf(stderr, "Render: %s; errors=%d\n", engine->renderer.stats().c_str(), engine->failures);
    [app.view close];
    return engine->failures ? 3 : 0;
}
int main(int argc, const char* argv[]) {
    @autoreleasepool {
        test = argc >= 3 && std::string_view(argv[1]) == "--verify";
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:test ? NSApplicationActivationPolicyProhibited
                                        : NSApplicationActivationPolicyRegular];
        root = fs::path(NSBundle.mainBundle.resourcePath.fileSystemRepresentation);
        fs::path saves;
        if (test) {
            out = fs::absolute(argv[2]);
            saves = out / "test-saves";
        } else {
            NSURL* support = [NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory
                                                                  inDomains:NSUserDomainMask]
                                 .firstObject;
            saves = fs::path(support.fileSystemRepresentation) / "Town16Native";
        }
        try {
            engine = std::make_unique<town::Bridge>(root, saves, test, std::getenv("TOWN_LOW") != nullptr);
            __attribute__((objc_precise_lifetime)) Desktop* app = [Desktop new];
            if (test)
                return verify(app, argc > 3 ? @(argv[3]) : nil);
            installMenu();
            NSApp.delegate = app;
            [NSApp run];
            return 0;
        } catch (const std::exception& e) {
            fprintf(stderr, "Failed to start Town16: %s\n", e.what());
            if (!test) {
                NSAlert* alert = [NSAlert new];
                alert.messageText = @"无法启动十六小镇";
                alert.informativeText = [NSString stringWithUTF8String:e.what()];
                [alert runModal];
            }
            return 1;
        }
    }
}
