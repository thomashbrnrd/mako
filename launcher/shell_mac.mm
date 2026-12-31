#include "shell.hpp"

#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <Vision/Vision.h>
#import <WebKit/WebKit.h>

#include <crt_externs.h>
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <unistd.h>

#include <SDL3/SDL_scancode.h>

#include <map>
#include <mutex>
#include <set>

static NSString* text(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()] ?: @""; }

static shell::Page page;
static NSWindow* window;
static WKWebView* web;
static shell::Layer layer;
static NSView* game;           // under the page: where a game draws
static CAMetalLayer* picture;  // in it, for a game that we loaded
static NSSize drawn;           // its size
static bool full, turning;     // full screen: wanted, and macOS is on its way in or out, when it ignores requests

static bool is_full() { return window.styleMask & NSWindowStyleMaskFullScreen; }

static void fit_picture() {
  const NSSize room = game.bounds.size;
  const double scale = MIN(room.width / drawn.width, room.height / drawn.height);
  [CATransaction begin];
  CATransaction.disableActions = YES;
  picture.affineTransform = CGAffineTransformMakeScale(scale, scale);
  picture.position = CGPointMake((room.width - drawn.width * scale) / 2, (room.height - drawn.height * scale) / 2);
  [CATransaction commit];
}

// The keys that play (kKeys in players.cpp): the Mac's number of each, and SDL's.
static const std::map<int, SDL_Scancode> kKeys = {
    {49, SDL_SCANCODE_SPACE}, {36, SDL_SCANCODE_RETURN}, {1, SDL_SCANCODE_S},  {2, SDL_SCANCODE_D},    {3, SDL_SCANCODE_F},
    {17, SDL_SCANCODE_T},     {14, SDL_SCANCODE_E},      {15, SDL_SCANCODE_R}, {126, SDL_SCANCODE_UP}, {125, SDL_SCANCODE_DOWN},
    {123, SDL_SCANCODE_LEFT}, {124, SDL_SCANCODE_RIGHT}, {34, SDL_SCANCODE_I}, {40, SDL_SCANCODE_K},   {38, SDL_SCANCODE_J},
    {37, SDL_SCANCODE_L},     {18, SDL_SCANCODE_1},      {19, SDL_SCANCODE_2}, {20, SDL_SCANCODE_3},   {21, SDL_SCANCODE_4},
};
static std::set<int> keys_down;

static void tell_key(int key, bool down) {
  const auto found = kKeys.find(key);
  if (found == kKeys.end() || !(down ? keys_down.insert(key).second : keys_down.erase(key))) return;
  page.key(found->second, down);
}

static void let_go_of_keys() {  // their release would go to the page, or to another app
  while (!keys_down.empty()) tell_key(*keys_down.begin(), false);
}

@interface Window : NSWindow
@end
@implementation Window
- (void)keyDown:(NSEvent*)event {  // while the page is away
  if (event.isARepeat) return;
  if (event.keyCode == 53) page.message("pause");  // Escape
  tell_key(event.keyCode, true);
}

- (void)keyUp:(NSEvent*)event {
  tell_key(event.keyCode, false);
}

- (void)resignKeyWindow {
  [super resignKeyWindow];
  let_go_of_keys();
}
@end

@interface Host : NSObject <NSApplicationDelegate, NSWindowDelegate, WKScriptMessageHandler, WKURLSchemeHandler>
@end

@implementation Host
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app {
  return YES;
}

- (void)windowDidResize:(NSNotification*)note {  // full screen or not, or a TV plugged in
  if (picture) fit_picture();
}

// The player may also ask macOS for it: the green button, the end of the space.
- (void)windowWillEnterFullScreen:(NSNotification*)note {
  full = turning = true;
}

- (void)windowWillExitFullScreen:(NSNotification*)note {
  full = false;
  turning = true;
}

- (void)windowDidEnterFullScreen:(NSNotification*)note {
  turning = false;
  shell::set_fullscreen(full);
}

- (void)windowDidExitFullScreen:(NSNotification*)note {
  turning = false;
  shell::set_fullscreen(full);
}

- (void)windowDidFailToEnterFullScreen:(NSWindow*)which {
  full = turning = false;
}

- (void)windowDidFailToExitFullScreen:(NSWindow*)which {
  full = true;
  turning = false;
}

- (void)applicationWillTerminate:(NSNotification*)note {
  if (picture) _exit(0);  // the game still runs: it must not see its variables go
}

// The HOME menu must not stay above the app that the player goes to.
- (void)applicationDidResignActive:(NSNotification*)note {
  if (layer == shell::Layer::Over && !picture) window.level = NSNormalWindowLevel;
}

- (void)applicationDidBecomeActive:(NSNotification*)note {
  if (layer == shell::Layer::Over && !picture) window.level = NSScreenSaverWindowLevel;
}

- (void)userContentController:(WKUserContentController*)controller didReceiveScriptMessage:(WKScriptMessage*)message {
  if ([message.body isKindOfClass:NSString.class]) page.message([message.body UTF8String]);
}

- (void)webView:(WKWebView*)view startURLSchemeTask:(id<WKURLSchemeTask>)task {
  NSURL* url = task.request.URL;
  const auto file = page.file(url.path.UTF8String ?: "");
  NSData* data = file.empty() ? nil : [NSData dataWithContentsOfFile:text(file.string())];
  NSDictionary* types = @{@"html" : @"text/html; charset=utf-8", @"css" : @"text/css", @"js" : @"text/javascript", @"png" : @"image/png"};
  NSDictionary* headers = @{@"Content-Type" : types[url.pathExtension] ?: @"application/octet-stream", @"Cache-Control" : @"no-store"};
  [task didReceiveResponse:[[NSHTTPURLResponse alloc] initWithURL:url statusCode:data ? 200 : 404 HTTPVersion:nil headerFields:headers]];
  if (data) [task didReceiveData:data];
  [task didFinish];
}

- (void)webView:(WKWebView*)view stopURLSchemeTask:(id<WKURLSchemeTask>)task {
}
@end

static void tick_after(double seconds) {
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, int64_t(seconds * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
    tick_after(page.tick());
  });
}

static NSMenuItem *hiding, *quitting;

void shell::name_menu(const std::string& hide, const std::string& quit) {
  hiding.title = @(hide.c_str());
  quitting.title = @(quit.c_str());
}

void shell::run(const Page& the_page, bool fullscreen) {
  page = the_page;
  NSApplication* app = NSApplication.sharedApplication;
  app.activationPolicy = NSApplicationActivationPolicyRegular;
  static Host* host = [Host new];
  app.delegate = host;
  NSMenu* menu = [NSMenu new];
  hiding = [menu addItemWithTitle:@"Hide Mako" action:@selector(hide:) keyEquivalent:@"h"];
  quitting = [menu addItemWithTitle:@"Quit Mako" action:@selector(terminate:) keyEquivalent:@"q"];
  app.mainMenu = [NSMenu new];
  [app.mainMenu addItemWithTitle:@"Mako" action:nil keyEquivalent:@""].submenu = menu;

  WKWebViewConfiguration* setup = [WKWebViewConfiguration new];
  setup.mediaTypesRequiringUserActionForPlayback = WKAudiovisualMediaTypeNone;  // the music does not wait for a click
  [setup setURLSchemeHandler:host forURLScheme:@"mako"];
  [setup.userContentController addScriptMessageHandler:host name:@"mako"];
  window = [[Window alloc] initWithContentRect:NSMakeRect(0, 0, 1280, 800)
                                     styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable |
                                               NSWindowStyleMaskResizable | NSWindowStyleMaskFullSizeContentView
                                       backing:NSBackingStoreBuffered
                                         defer:NO];
  window.title = @"Mako";
  window.titleVisibility = NSWindowTitleHidden;
  window.titlebarAppearsTransparent = YES;
  window.contentMinSize = NSMakeSize(800, 500);
  window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
  window.delegate = host;
  window.releasedWhenClosed = NO;
  web = [[WKWebView alloc] initWithFrame:window.contentView.bounds configuration:setup];
  [web setValue:@NO forKey:@"drawsBackground"];  // the page paints its own, but for the HOME menu
  window.contentView = [[NSView alloc] initWithFrame:web.frame];
  game = [[NSView alloc] initWithFrame:web.frame];
  game.wantsLayer = YES;
  for (NSView* view in @[ game, web ]) {
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [window.contentView addSubview:view];
  }
  [web loadRequest:[NSURLRequest requestWithURL:[NSURL URLWithString:@"mako://app/index.html"]]];
  [window center];
  [window makeKeyAndOrderFront:nil];
  [window makeFirstResponder:web];
  // Hidden behind a game, the launcher still has to see the buttons that lead back to it.
  static id awake = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep
                                                                 reason:@"Watching the controller"];
  (void)awake;
  dispatch_async(dispatch_get_main_queue(), ^{
    [app activate];
    if (fullscreen) set_fullscreen(true);
  });
  tick_after(0);
  [app run];
}

void shell::quit() { [NSApp terminate:nil]; }

void shell::script(const std::string& code) { [web evaluateJavaScript:text(code) completionHandler:nil]; }

void shell::on_main(std::function<void()> work) {
  dispatch_async(dispatch_get_main_queue(), ^{
    work();
  });
}

shell::Screen shell::screen() {
  NSScreen* on = window.screen ?: NSScreen.mainScreen;
  const NSRect r = on.frame;
  const double top = NSMaxY(NSScreen.screens.firstObject.frame) - NSMaxY(r);
  return {int([NSScreen.screens indexOfObject:on]), int(r.origin.x), int(top), int(r.size.width), int(r.size.height)};
}

void shell::set_fullscreen(bool on) {
  full = on;
  if (!turning && is_full() != on) [window toggleFullScreen:nil];
}

static void fade(id what, double to, void (^then)()) {
  [NSAnimationContext
      runAnimationGroup:^(NSAnimationContext* how) {
        how.duration = 0.25;
        [[what animator] setAlphaValue:to];
      }
      completionHandler:then];
}

static void show_page(bool shown) {
  fade(web, shown, ^{
    if (!picture || layer != shell::Layer::Behind) return;
    [window makeFirstResponder:window];
    [NSCursor setHiddenUntilMouseMoves:YES];
  });
  if (shown) let_go_of_keys(), [window makeFirstResponder:web];
}

static id<NSObject> awake;

shell::Surface shell::show_surface() {
  drawn = game.bounds.size;
  if (full && (turning || !is_full())) {  // it will have the whole screen, but for the band beside the camera
    drawn = window.screen.frame.size;
    drawn.height -= window.screen.safeAreaInsets.top;
  }
  picture = [CAMetalLayer layer];
  picture.anchorPoint = CGPointZero;
  picture.bounds = CGRectMake(0, 0, drawn.width, drawn.height);
  fit_picture();
  picture.contentsScale = window.backingScaleFactor;
  [game.layer addSublayer:picture];
  game.layer.backgroundColor = NSColor.blackColor.CGColor;
  awake = [NSProcessInfo.processInfo
      beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical | NSActivityIdleDisplaySleepDisabled
                        reason:@"Playing"];
  return {(__bridge void*)picture, uint32_t(drawn.width), uint32_t(drawn.height), float(window.backingScaleFactor)};
}

void shell::drop_surface() {
  [picture removeFromSuperlayer];
  picture = nil;
  [NSProcessInfo.processInfo endActivity:awake];
  show_page(true);
}

static std::vector<std::string> again;  // the command of the next launcher
static std::vector<char*> again_words;
static std::string crash_log;

static posix_spawnattr_t as_new;  // none of our files, nor of what we do with signals

// Prepared in advance: a program that has just crashed can do little more.
static void replace_us() {
  pid_t next;
  posix_spawn(&next, again_words[0], nullptr, &as_new, again_words.data(), *_NSGetEnviron());
}

static void crashed(int) {
  replace_us();
  alarm(1);  // should the next lines wait for something that the crash left taken
  void* calls[64];
  const int file = open(crash_log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  backtrace_symbols_fd(calls, backtrace(calls, 64), file);
  _exit(1);
}

static void prepare(const std::vector<std::string>& words) {
  again = words;
  again.insert(again.begin(), NSBundle.mainBundle.executablePath.UTF8String);
  again_words.clear();
  for (std::string& word : again) again_words.push_back(word.data());
  again_words.push_back(nullptr);
  sigset_t all, none;
  sigfillset(&all);
  sigemptyset(&none);
  posix_spawnattr_init(&as_new);
  posix_spawnattr_setsigdefault(&as_new, &all);
  posix_spawnattr_setsigmask(&as_new, &none);
  posix_spawnattr_setflags(&as_new, POSIX_SPAWN_CLOEXEC_DEFAULT | POSIX_SPAWN_SETSIGDEF | POSIX_SPAWN_SETSIGMASK);
}

void shell::on_crash(const std::vector<std::string>& words, const std::filesystem::path& log) {
  prepare(words);
  crash_log = log.string();
  struct sigaction how = {};
  how.sa_handler = words.empty() ? SIG_DFL : crashed;
  how.sa_flags = SA_RESETHAND | SA_ONSTACK;
  for (const int signal : {SIGSEGV, SIGBUS, SIGILL, SIGTRAP, SIGFPE, SIGABRT}) sigaction(signal, &how, nullptr);
}

void shell::start_again(const std::vector<std::string>& words) {
  prepare(words);
  replace_us();
  _exit(0);
}

void shell::stand(Layer wanted) {
  layer = wanted;
  if (picture) return show_page(layer != Layer::Behind);
  // The windows of an app with a Dock icon do not show over the full screen of another.
  NSApp.activationPolicy = layer == Layer::Normal ? NSApplicationActivationPolicyRegular : NSApplicationActivationPolicyAccessory;
  const auto stand_above = [](bool above) {
    // On every space at once: a game in full screen has its own.
    window.collectionBehavior = above ? NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary |
                                            NSWindowCollectionBehaviorStationary
                                      : NSWindowCollectionBehaviorFullScreenPrimary;
    window.level = above ? NSScreenSaverWindowLevel : NSNormalWindowLevel;
  };
  window.ignoresMouseEvents = layer == Layer::Curtain;
  if (layer == Layer::Behind)
    return fade(window, 0, ^{
      if (layer != Layer::Behind) return;
      stand_above(false);
      window.alphaValue = 1;
    });
  if (layer == Layer::Over) {
    window.opaque = NO;
    window.backgroundColor = NSColor.clearColor;
    window.alphaValue = 0;  // the page may still show what it did before the game
  }
  stand_above(layer != Layer::Normal);
  if (layer == Layer::Over)
    fade(window, 1, nil);
  else
    window.alphaValue = 1;
}

bool shell::fills_screen(int64_t process) {
  const NSSize size = window.screen.frame.size;
  NSArray* all = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionAll, kCGNullWindowID));
  for (NSDictionary* w in all) {
    CGRect r;
    if ([w[(id)kCGWindowOwnerPID] longLongValue] == process && [w[(id)kCGWindowLayer] intValue] == 0 &&
        CGRectMakeWithDictionaryRepresentation((CFDictionaryRef)w[(id)kCGWindowBounds], &r) && r.size.width >= size.width &&
        r.size.height > 0.9 * size.height)  // macOS keeps a band beside the camera
      return true;
  }
  return false;
}

static int64_t in_front;

// macOS leaves the launcher in front until it gives its place up, and a game takes a moment to be an app.
static void yield_to(int64_t process, int tries) {
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 4), dispatch_get_main_queue(), ^{
    if (in_front != process || !tries) return;
    NSRunningApplication* game = [NSRunningApplication runningApplicationWithProcessIdentifier:pid_t(process)];
    if (game.active) return;
    if (game.finishedLaunching) {
      [NSApp yieldActivationToApplication:game];
      [game activateWithOptions:0];
    }
    yield_to(process, tries - 1);
  });
}

void shell::bring_to_front(int64_t process) {
  in_front = picture ? 0 : process;
  if (in_front)
    yield_to(process, 40);
  else
    [NSApp activateIgnoringOtherApps:YES];  // a plain request may be refused: the game had the front, not the launcher
}

bool shell::escape_pressed(int64_t) { return false; }  // our window has it

void shell::freeze(int64_t process, bool frozen) { kill(pid_t(process), frozen ? SIGSTOP : SIGCONT); }

void shell::ask_to_quit(int64_t process) { kill(pid_t(process), SIGTERM); }

std::string shell::tar() { return "/usr/bin/tar"; }

static bool run(NSString* tool, NSArray<NSString*>* words) {
  NSTask* task = [NSTask new];
  task.executableURL = [NSURL fileURLWithPath:tool];
  task.arguments = words;
  task.standardOutput = task.standardError = NSFileHandle.fileHandleWithNullDevice;
  if (![task launchAndReturnError:nil]) return false;
  [task waitUntilExit];
  return task.terminationStatus == 0;
}

// An app out of a disk image, if its signature is right.
static bool copy_app(const std::filesystem::path& archive, NSString* name, NSArray<NSString*>* signature, NSString* to) {
  NSString* image = text(archive.string());
  NSString* open = [image stringByAppendingString:@".open"];
  NSString* app = [open stringByAppendingPathComponent:name];
  NSArray* eject = @[ @"detach", @"-force", open ];  // or it may wait 10 s for a system service that looks at it
  run(@"/usr/bin/hdiutil", eject);                   // left by an installation that Mako did not finish
  if (!run(@"/usr/bin/hdiutil", @[ @"attach", image, @"-nobrowse", @"-readonly", @"-mountpoint", open ])) return false;
  [NSFileManager.defaultManager removeItemAtPath:to error:nil];
  NSArray* check = [[@[ @"--verify", @"--strict" ] arrayByAddingObjectsFromArray:signature] arrayByAddingObject:app];
  const bool ok = run(@"/usr/bin/codesign", check) && [NSFileManager.defaultManager copyItemAtPath:app toPath:to error:nil];
  run(@"/usr/bin/hdiutil", eject);
  return ok;
}

std::string shell::update_archive() { return "Mako-Mac.dmg"; }

bool shell::place_update(const std::filesystem::path& archive) {
  @autoreleasepool {
    NSURL* app = NSBundle.mainBundle.bundleURL;
    NSURL* part = [app.URLByDeletingLastPathComponent URLByAppendingPathComponent:@".Mako.part"];
    return copy_app(archive, @"Mako.app", @[], part.path) && [NSFileManager.defaultManager replaceItemAtURL:app
                                                                                              withItemAtURL:part
                                                                                             backupItemName:nil
                                                                                                    options:0
                                                                                           resultingItemURL:nil
                                                                                                      error:nil];
  }
}

std::filesystem::path shell::dolphin_data() {
  return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Dolphin"].UTF8String;
}

std::vector<shell::Box> shell::writing(const std::filesystem::path& cover, Box part) {
  static std::mutex one_at_a_time;  // side by side, Vision's requests wait for each other forever
  std::lock_guard lock(one_at_a_time);
  std::vector<Box> found;
  @autoreleasepool {
    NSData* data = [NSData dataWithContentsOfFile:text(cover.string())];
    CGImageRef whole = [NSBitmapImageRep imageRepWithData:data].CGImage;
    if (!whole) return found;
    const double w = CGImageGetWidth(whole), h = CGImageGetHeight(whole);
    CGImageRef image = CGImageCreateWithImageInRect(whole, CGRectMake(part.x * w, part.y * h, part.width * w, part.height * h));
    VNRecognizeTextRequest* words = [VNRecognizeTextRequest new];
    VNDetectTextRectanglesRequest* shapes = [VNDetectTextRectanglesRequest new];  // sees fancier lettering
    [[[VNImageRequestHandler alloc] initWithCGImage:image options:@{}] performRequests:@[ words, shapes ] error:nil];
    CGImageRelease(image);
    for (NSArray* results in @[ words.results ?: @[], shapes.results ?: @[] ])
      for (VNDetectedObjectObservation* seen in results) {
        const CGRect b = seen.boundingBox;
        found.push_back({b.origin.x, 1 - b.origin.y - b.size.height, b.size.width, b.size.height});
      }
  }
  return found;
}
