#pragma once
#import <GameController/GameController.h>
#include "Sound.hpp"
Motor motor;
bool keys[256] = {};
struct Controls {
    bool held[16] = {}, hadPad = false;
    void button(int i, bool pressed, Action a) {
        if (pressed && !held[i])
            game.act(a);
        held[i] = pressed;
    }
    void poll() {
        GCExtendedGamepad *pad = nil;
        for (GCController *c in GCController.controllers)
            if (c.extendedGamepad) {
                pad = c.extendedGamepad;
                break;
            }
        sample(pad);
    }
    void sample(GCExtendedGamepad *pad) {
        Game &g = game;
        if (hadPad && !pad && g.screen == Drive)
            g.act(Back);
        hadPad = g.pad = pad != nil;
        Input a;
        a.gas = max(float(keys[13] || keys[126]), pad.rightTrigger.value);
        a.brake = max(float(keys[1] || keys[125]), pad.leftTrigger.value);
        float stick = pad.leftThumbstick.xAxis.value;
        a.turn = clamp(float(keys[2] || keys[124]) - float(keys[0] || keys[123]) +
                           copysignf(sat((fabsf(stick) - .064) / .936), stick),
                       -1.f, 1.f);
        a.hand = keys[49] || pad.buttonA.pressed;
        a.clutch = keys[56] || pad.leftShoulder.pressed;
        a.look = keys[9] || pad.rightThumbstickButton.pressed;
        a.rewind = keys[6] || pad.leftThumbstickButton.pressed;
        P right = {pad.rightThumbstick.xAxis.value, pad.rightThumbstick.yAxis.value};
        a.right = unit(right) * sat((simd_length(right) - .16f) / .84f);
        g.in = a;

        bool drive = g.screen == Drive;
        button(0, pad.dpad.up.pressed, drive || g.screen == Map ? ToggleMap : Prev);
        button(1, pad.dpad.down.pressed, drive ? Units : Next);
        button(2, pad.dpad.left.pressed, drive ? Mute : Left);
        button(3, pad.dpad.right.pressed, drive ? Telemetry : Right);
        button(4, pad.buttonMenu.pressed, Back);
        button(5, pad.buttonY.pressed, drive ? Camera : Settings);
        button(6, pad.buttonB.pressed, drive ? ShiftUp : Back);
        button(7, pad.buttonX.pressed, drive ? ShiftDown : Configure);
        button(8, pad.rightShoulder.pressed, g.screen == Garage ? Camera : Reset);
        button(12, pad.buttonOptions.pressed, Timing);
        button(11, pad.leftShoulder.pressed, PowerMode);
        if (g.screen == Garage)
            button(10, pad.rightThumbstickButton.pressed, Telemetry);
        else
            held[10] = pad.rightThumbstickButton.pressed;
        if (!drive)
            button(9, pad.buttonA.pressed, Confirm);
        else
            held[9] = pad.buttonA.pressed;
    }
    void key(int k, bool pressed) {
        if (k >= 256)
            return;
        keys[k] = pressed;
        if (k == 56)
            game.in.clutch = pressed;
        if (!pressed)
            return;
        switch (k) {
        case 48:
            game.act(Timing);
            break;
        case 36:
        case 76:
            game.act(Confirm);
            break;
        case 53:
            game.act(Back);
            break;
        case 123:
        case 0:
            game.act(Left);
            break;
        case 124:
        case 2:
            game.act(Right);
            break;
        case 126:
        case 13:
            game.act(Prev);
            break;
        case 125:
        case 1:
            game.act(Next);
            break;
        case 8:
            game.act(Camera);
            break;
        case 15:
            game.act(Reset);
            break;
        case 14:
            game.in.clutch = keys[56] || game.in.clutch;
            game.act(ShiftUp);
            break;
        case 12:
            game.in.clutch = keys[56] || game.in.clutch;
            game.act(ShiftDown);
            break;
        case 46:
            game.act(ToggleMap);
            break;
        case 4:
            game.act(Settings);
            break;
        case 3:
            game.act(Telemetry);
            break;
        case 11:
            game.act(PowerMode);
            break;
        case 45:
            game.act(Configure);
            break;
        case 40:
            game.act(Units);
            break;
        case 32:
            game.act(Mute);
            break;
        }
    }
} controls;
#include "../tests/live.hpp"
@interface DriveView : MTKView
@end
@implementation DriveView
- (BOOL)acceptsFirstResponder {
    return YES;
}
static bool draggingVolume = false;
- (void)mouseUp:(NSEvent *)event {
    draggingVolume = false;
}
- (void)mouseDragged:(NSEvent *)event {
    if (!draggingVolume || (game.screen != Garage && game.screen != Pause))
        return;
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    float start = game.screen == Garage ? 255 : engine.hud.W / 2 - 53;
    game.setVolume(roundf((p.x * 900 / self.bounds.size.height - start) / 1.64f));
}
- (void)mouseDown:(NSEvent *)event {
    draggingVolume = false;
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    float k = 900 / self.bounds.size.height;
    float x = p.x * k, y = 900 - p.y * k;
    if (game.screen == Garage && game.inspecting) {
        if (y > 786 && x < engine.hud.W * .35f)
            game.act(Left);
        else if (y > 786 && x > engine.hud.W * .65f)
            game.act(Right);
        else if (y < 135 || y > 786)
            game.act(Back);
        else
            game.act(fabsf(game.showroom) < .7f ? Prev : Next);
        return;
    }
    if (game.screen == Garage && x >= engine.hud.W - 302 && x <= engine.hud.W - 68 && y >= 232 && y <= 282) {
        game.act(PowerMode);
        return;
    }
    if (game.screen == Garage && x >= engine.hud.W - 302 && x <= engine.hud.W - 68 && y >= 174 && y <= 224) {
        game.act(Camera);
        return;
    }
    if (game.screen == Garage && x >= engine.hud.W - 302 && x <= engine.hud.W - 68 && y >= 116 && y <= 166) {
        game.act(Telemetry);
        return;
    }
    if (game.screen == Difficulty) {
        int i = roundf((y - 158) / 53);
        if (i >= 0 && i < game.settingCount && fabsf(x - engine.hud.W / 2) < 470) {
            game.setting = i;
            game.adjust(x < engine.hud.W / 2 ? -1 : 1);
        } else if (y > 790)
            game.act(Back);
        return;
    }
    if (game.screen == Garage && x >= 70 && x <= 535) {
        if (y >= 725 && y <= 793) {
            game.act(Confirm);
            return;
        }
        if (y >= 826 && y <= 870) {
            game.act(x < 300 ? Configure : Settings);
            return;
        }
        int r = roundf((y - engine.hud.garageTop) / engine.hud.garageStep);
        if (r < 0 || r >= game.rowCount() || (r == 3 && game.mode == 2))
            return;
        game.row = r;
        if (r == game.volumeRow() && x >= 245 && x <= 429) {
            draggingVolume = true;
            [self mouseDragged:event];
            return;
        }
        game.act(x < 309 ? Left : Right);
    } else if (game.screen == Pause && fabsf(x - engine.hud.W / 2) < 204) {
        int r = roundf((y - engine.hud.pauseTop) / engine.hud.pauseStep);
        if (r >= 0 && r < game.pauseRows()) {
            game.row = r;
            if (r == 3 && x >= engine.hud.W / 2 - 63 && x <= engine.hud.W / 2 + 121) {
                draggingVolume = true;
                [self mouseDragged:event];
                return;
            }
            game.act(!game.mode && r == 4 && x < engine.hud.W / 2 ? Left : Confirm);
        }
    } else if (game.screen == Map && !game.mode && x >= 34 && x <= 425 && y >= 216 && y <= 671) {
        game.destination = clamp(int(roundf((y - 251) / 77)), 0, RouteCount - 1);
        game.act(Confirm);
    } else if (game.screen == Help || game.screen == Map)
        game.act(Back);
}
- (void)keyDown:(NSEvent *)event {
    if (!event.isARepeat)
        controls.key(event.keyCode, true);
}
- (void)keyUp:(NSEvent *)event {
    controls.key(event.keyCode, false);
}
- (void)flagsChanged:(NSEvent *)event {
    keys[56] = !!(event.modifierFlags & NSEventModifierFlagShift);
    game.in.clutch = keys[56];
}
@end
// Keep transient UI state out of the saved garage selection.
using Selection = array<int, 8>;
static Selection selection(const Game &g) {
    return {g.car, g.mode, g.track, g.laps, g.cockpit, g.muted, g.showTiming, g.destination};
}
static void restoreSelection(Game &g, NSArray *a) {
    if (a.count != Selection{}.size()) return;
    for (id n in a) if (![n isKindOfClass:NSNumber.class]) return;
    g.car = clamp([a[0] intValue], 0, CarCount - 1);
    g.mode = clamp([a[1] intValue], 0, 2);
    g.track = clamp([a[2] intValue], 0, (g.mode ? trackCount : RouteCount) - 1);
    g.laps = clamp([a[3] intValue], 1, 3);
    g.cockpit = [a[4] boolValue];
    g.muted = [a[5] boolValue];
    g.showTiming = [a[6] boolValue];
    g.destination = clamp([a[7] intValue], 0, int(RouteCount) - 1);
}
static NSUserDefaults *preferences;
@interface Host : NSObject <NSApplicationDelegate, MTKViewDelegate, NSWindowDelegate>
@property(strong) NSWindow *window;
@property(strong) DriveView *view;
@end
static bool checkWindow = false;
@implementation Host {
    NSUInteger initialWidth, initialHeight;
    int testFrame;
    NSArray *lastOptions;

    double last, accum, measure;
    double syncTestStart;
    bool syncEnabled, drawQueued;
    CADisplayLink *screenLink;
    id<MTLTexture> latestFrame;
    bool acquiring;
    NSUInteger presented, testPresented;
    int frames;
    bool cursorHidden;
    Selection previous;
    array<int, Game::settingCount + CarCount> cachedAssists;
    bool haveAssists;
    int savedVolume;
    bool savedMetric, savedFPS, savedBoost, savedSync;
    int savedTraffic, savedQuality;
}
- (void)hidePointer:(BOOL)hide {
    if (hide == cursorHidden || testingWindow || checkWindow) return;
    cursorHidden = hide;
    if (hide) [NSCursor hide];
    else [NSCursor unhide];
}
- (void)windowDidResignKey:(NSNotification *)note {
    [self hidePointer:NO];
}
- (void)loadPreferences:(NSUserDefaults *)defaults {
    preferences = defaults;
    for (int i = 0; i < CarCount; i++)
        for (int j = 0; j < trackCount; j++) {
            game.alternateBest[i][j] = [preferences
                floatForKey:[NSString stringWithFormat:@"Tour4Best-%d-%d", i, j]];
            game.best[i][j] = [preferences
                floatForKey:[NSString stringWithFormat:@"Tour4Boost-%d-%d", i, j]];
        }
    if ([preferences boolForKey:@"StockSpeed"])
        game.act(PowerMode);
    savedBoost = game.boosted;
    if ([preferences objectForKey:@"FreeDriveTraffic"])
        game.traffic =
            clamp((int)[preferences integerForKey:@"FreeDriveTraffic"], 0, 3);
    savedFPS = game.showFPS = [preferences boolForKey:@"ShowFPS"];
    savedMetric = game.metric = ![preferences boolForKey:@"UseMPH"];
    if ([preferences objectForKey:@"GraphicsLevel"])
        game.quality = clamp(int([preferences integerForKey:@"GraphicsLevel"]), 0, 3);
    checkWindow = [NSProcessInfo.processInfo.arguments containsObject:@"--graphics-check"];
    if ([preferences objectForKey:@"MasterVolume"])
        game.setVolume((int)[preferences integerForKey:@"MasterVolume"]);
    savedVolume = game.volume;
    savedSync = game.vsync = ![preferences boolForKey:@"DisableVSync"];
    if (checkWindow) {
        fprintf(stderr, "Starting with VSync %s\n", game.vsync ? "On" : "Off");
        game.quality = 2;
        game.muted = true;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
          fprintf(stderr, "Timeout after %d frames\n", self->testFrame);
          exit(2);
        });
    }
    lastOptions = [preferences arrayForKey:@"Difficulty32"];
    if (!testingWindow && !checkWindow && lastOptions.count == game.settingCount + CarCount) {
        for (int i = 0; i < game.settingCount; i++)
            if (i != 6)
                game.setValue(i, [lastOptions[i] intValue]);
        for (int j = 0; j < CarCount; j++) {
            int v = [lastOptions[game.settingCount + j] intValue];
            game.manual[j] = v == 1 || v == 2;
            game.plainManual[j] = v == 1;
        }
    }
    if (!testingWindow && !checkWindow) {
        restoreSelection(game, [preferences arrayForKey:@"Garage16"]);
        game.saveLap = [](int car, int track, bool boost, float lap) {
            [preferences setFloat:lap
                forKey:[NSString stringWithFormat:boost ? @"Tour4Boost-%d-%d" : @"Tour4Best-%d-%d", car, track]];
        };
        previous = selection(game);
    }
    savedQuality = game.quality;
    savedTraffic = game.traffic;
}
- (void)persistPreferences {
    if (testingWindow || checkWindow || !preferences) return;
    Selection current = selection(game);
    if (previous != current) {
        NSMutableArray *values = [NSMutableArray array];
        for (int n : current) [values addObject:@(n)];
        [preferences setObject:values forKey:@"Garage16"];
        previous = current;
    }
    if (savedVolume != game.volume) {
        savedVolume = game.volume;
        [preferences setInteger:savedVolume forKey:@"MasterVolume"];
    }
    if (savedSync != game.vsync) {
        savedSync = game.vsync;
        [preferences setBool:!game.vsync forKey:@"DisableVSync"];
    }
    decltype(cachedAssists) currentAssists;
    for (int j = 0; j < game.settingCount; ++j)
        currentAssists[j] = j == 6 ? 0 : game.value(j);
    for (int j = 0; j < CarCount; ++j)
        currentAssists[game.settingCount+j] = !game.manual[j] ? 0 : game.plainManual[j] ? 1 : 2;
    if (!haveAssists || cachedAssists != currentAssists) {
        haveAssists = true;
        cachedAssists = currentAssists;
        NSMutableArray *opts = [NSMutableArray array];
        for (int n : currentAssists) [opts addObject:@(n)];
        if (![lastOptions isEqualToArray:opts]) {
            lastOptions = opts;
            [preferences setObject:opts forKey:@"Difficulty32"];
        }
    }
    if (savedQuality != game.quality) {
        savedQuality = game.quality;
        [preferences setInteger:savedQuality forKey:@"GraphicsLevel"];
    }
    if (savedBoost != game.boosted) {
        savedBoost = game.boosted;
        [preferences setBool:!game.boosted forKey:@"StockSpeed"];
    }
    if (savedFPS != game.showFPS) {
        savedFPS = game.showFPS;
        [preferences setBool:game.showFPS forKey:@"ShowFPS"];
    }
    if (savedMetric != game.metric) {
        savedMetric = game.metric;
        [preferences setBool:!game.metric forKey:@"UseMPH"];
    }
    if (savedTraffic != game.traffic) {
        savedTraffic = game.traffic;
        [preferences setInteger:savedTraffic forKey:@"FreeDriveTraffic"];
    }
}
- (BOOL)canRender {
    return checkWindow || (testingWindow && live.allowOccluded) ||
           ((self.window.occlusionState & NSWindowOcclusionStateVisible) && (testingWindow || NSApp.active));
}
// MTKView's automatic timer follows the display even if layer sync is off.
// Queue just one explicit draw, yielding to AppKit between submissions.
// Metal's drawable pool and the renderer's in-flight limit provide backpressure.
- (void)queueFrameAfter:(int64_t)delay {
    if (drawQueued || !self.view || syncEnabled || ![self canRender])
        return;
    drawQueued = true;
    dispatch_block_t draw = ^{
      self->drawQueued = false;
      if (!self->syncEnabled && [self canRender])
          [self.view draw];
    };
    if (delay)
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, delay), dispatch_get_main_queue(), draw);
    else
        dispatch_async(dispatch_get_main_queue(), draw);
}
- (void)displayTick:(CADisplayLink *)link {
    if (link == screenLink && [self canRender])
        [self.view draw];
}
- (void)applySync {
    [screenLink invalidate];
    screenLink = nil;
    syncEnabled = game.vsync;
    self.view.paused = YES;
    self.view.enableSetNeedsDisplay = NO;
    self.view.framebufferOnly = syncEnabled;
    latestFrame = nil;
    ((CAMetalLayer *)self.view.layer).displaySyncEnabled = syncEnabled;
    NSScreen *screen = self.window.screen ?: NSScreen.mainScreen;
    NSInteger hz = screen.maximumFramesPerSecond;
    NSNumber *number = screen.deviceDescription[@"NSScreenNumber"];
    if (number) {
        CGDisplayModeRef mode = CGDisplayCopyDisplayMode(number.unsignedIntValue);
        if (mode) {
            double activeHz = CGDisplayModeGetRefreshRate(mode);
            if (activeHz >= 1)
                hz = lround(activeHz);
            CGDisplayModeRelease(mode);
        }
    }
    self.view.preferredFramesPerSecond = hz > 0 ? hz : 60;
    frames = 0;
    engine.fps = measure = 0;
    if (syncEnabled) {
        // Follow the window's display even when the built-in panel runs at 60 Hz.
        screenLink = [self.view displayLinkWithTarget:self selector:@selector(displayTick:)];
        if (hz > 0)
            screenLink.preferredFrameRateRange = CAFrameRateRangeMake(MIN(30, hz), hz, hz);
        [screenLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    } else
        [self queueFrameAfter:0];
}
// WindowServer can withhold drawables until the next display refresh even
// when layer sync is disabled. Keep only the latest frame for presentation.
// The render and copy commands share a queue, so no reader can see a partial
// frame. All state, including resizing and mode changes, stays on the main thread.
- (id<MTLTexture>)uncappedTarget {
    CGSize size = self.view.drawableSize;
    if (size.width < 1 || size.height < 1)
        return nil;
    if (!latestFrame || latestFrame.width != size.width || latestFrame.height != size.height) {
        auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:self.view.colorPixelFormat
                                                                    width:(NSUInteger)size.width
                                                                   height:(NSUInteger)size.height
                                                                mipmapped:NO];
        d.storageMode = MTLStorageModePrivate;
        d.usage = MTLTextureUsageRenderTarget;
        latestFrame = [self.view.device newTextureWithDescriptor:d];
    }
    return latestFrame;
}
- (void)requestPresentation {
    if (acquiring)
        return;
    acquiring = true;
    CAMetalLayer *layer = (CAMetalLayer *)self.view.layer;
    id<MTLTexture> frame = latestFrame;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE, 0), ^{
      @autoreleasepool {
          id<CAMetalDrawable> drawable = [layer nextDrawable];
          dispatch_async(dispatch_get_main_queue(), ^{
            self->acquiring = false;
            if (!drawable || self->syncEnabled || self->latestFrame != frame || ![self canRender] ||
                drawable.texture.width != frame.width || drawable.texture.height != frame.height ||
                drawable.texture.framebufferOnly)
                return;
            auto cb = [engine.queue commandBuffer];
            auto blit = [cb blitCommandEncoder];
            [blit copyFromTexture:frame toTexture:drawable.texture];
            [blit endEncoding];
            [cb presentDrawable:drawable];
            if (checkWindow)
                [cb addCompletedHandler:^(id<MTLCommandBuffer> done) {
                  if (done.error) {
                      NSLog(@"%@", done.error);
                      exit(8);
                  }
                }];
            [cb commit];
            self->presented++;
          });
      }
    });
}
- (void)windowDidChangeScreen:(NSNotification *)note {
    if (self.view && self.window.screen)
        [self applySync];
}
- (void)applicationDidChangeScreenParameters:(NSNotification *)note {
    if (self.view)
        [self applySync];
}
- (void)applicationDidBecomeActive:(NSNotification *)note {
    [self queueFrameAfter:0];
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    id<MTLDevice> gpu = MTLCreateSystemDefaultDevice();
    if (!gpu) {
        NSAlert *a = [NSAlert new];
        a.messageText = @"Metal graphics are unavailable.";
        [a runModal];
        [NSApp terminate:nil];
        return;
    }
    [self loadPreferences:NSUserDefaults.standardUserDefaults];
    engine.setup(game, gpu, shader());
    NSMenu *bar = [NSMenu new];
    NSMenuItem *item = [bar addItemWithTitle:@"Kaze" action:nil keyEquivalent:@""];
    NSMenu *appMenu = [NSMenu new];
    item.submenu = appMenu;
    [appMenu addItemWithTitle:@"Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];
    [appMenu addItemWithTitle:@"Quit Kaze" action:@selector(terminate:) keyEquivalent:@"q"];
    NSApp.mainMenu = bar;
    NSRect screen = NSScreen.mainScreen.visibleFrame;
    double width = min(screen.size.width * .93, screen.size.height * 1.57);
    NSRect rect = NSMakeRect(0, 0, width, width * 9 / 16);
    self.window =
        [[NSWindow alloc] initWithContentRect:rect
                                    styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                              NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    self.window.releasedWhenClosed = NO;
    self.window.title = @"Kaze  /  Motor Club  ·  Australia 3.2";
    self.window.delegate = self;
    self.window.contentMinSize = NSMakeSize(800, 500);
    self.window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
    self.view = [[DriveView alloc] initWithFrame:rect device:gpu];
    self.view.autoResizeDrawable = YES;
    self.view.paused = YES;
    self.view.delegate = self;
    self.window.contentView = self.view;
    [self.window center];
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--background"]) {
        [self.window orderBack:nil];
    } else {
        [self.window makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
    }
    [self.window makeFirstResponder:self.view];
    [self applySync];
    motor.start();
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
    return YES;
}
- (void)windowDidChangeOcclusionState:(NSNotification *)note {
    if (!(self.window.occlusionState & NSWindowOcclusionStateVisible)) {
        [self hidePointer:NO];
        if (testingWindow && !live.allowOccluded)
            live.occluded();
        last = measure = 0;
        frames = 0;
        engine.fps = 0;
        if (!testingWindow && !checkWindow && game.screen == Drive)
            game.act(Back);
        motor.volume = 0;
    } else
        [self queueFrameAfter:0];
}
- (void)applicationWillResignActive:(NSNotification *)note {
    if (testingWindow || checkWindow)
        return;
    [self hidePointer:NO];
    memset(keys, 0, sizeof(keys));
    if (game.screen == Drive)
        game.act(Back);
    motor.volume = 0;
}
- (void)applicationWillTerminate:(NSNotification *)note {
    [self hidePointer:NO];
    [self persistPreferences];
    [motor.audio stop];
}
- (void)mtkView:(MTKView *)view drawableSizeWillChange:(CGSize)size {
}
- (void)drawInMTKView:(MTKView *)view {
    @autoreleasepool {
        double now = CACurrentMediaTime();
        bool covered = !(self.window.occlusionState & NSWindowOcclusionStateVisible);
        if (engine.frameNum > 0 && ![self canRender]) {
            if (testingWindow)
                live.occluded();
            last = measure = 0;
            frames = 0;
            engine.fps = 0;
            return;
        }
        if (testingWindow || checkWindow) {
            if (testingWindow)
                live.step(last ? now - last : 0);
            controls.sample(nil);
        } else
            controls.poll();
        if (checkWindow && testFrame < 64 && testFrame % 8 == 0) {
            if (testFrame == 32)
                game.start();
            if (testFrame)
                game.quality = (game.quality + 3) % 4;
        }
        if (checkWindow && testFrame >= 64) {
            game.quality = 0;
            game.showFPS = true;
            bool sync = testFrame < 184 || testFrame >= 304;
            if (game.vsync != sync) {
                game.act(Back);
                game.row = game.pauseSyncRow();
                game.act(Confirm);
                game.act(Back);
                if (game.vsync != sync || game.screen != Drive) {
                    fprintf(stderr, "Sync test failed on frame %d in screen %d, vsync=%d\n", testFrame,
                            int(game.screen), game.vsync);
                    exit(6);
                }
            }
        }
        if (game.vsync != syncEnabled)
            [self applySync];
        double dt = last ? min(.1, now - last) : 0;
        last = now;
        accum += dt;
        while (accum >= 1. / 120) {
            game.tick(1.f / 120);
            accum -= 1. / 120;
        }
        motor.sync(game);
        [self persistPreferences];
        [self hidePointer:game.screen == Drive && self.window.isKeyWindow && NSApp.active];
        // MTKView owns drawable sizing. Scaling the drawable here also
        // changes convertSizeToBacking on subsequent frames.
        id<CAMetalDrawable> drawable = syncEnabled ? view.currentDrawable : nil;
        id<MTLTexture> target = syncEnabled ? drawable.texture : [self uncappedTarget];
        if (target) {
            auto cb = engine.draw(game, target, drawable);
            if (syncEnabled)
                presented++;
            else
                [self requestPresentation];
            // Count complete frame submissions. When uncapped, presentation
            // may skip frames that a more recent render has superseded.
            if (!measure)
                measure = now;
            else {
                ++frames;
                if (now - measure >= .5) {
                    engine.fps = frames / (now - measure);
                    frames = 0;
                    measure = now;
                }
            }
            if (checkWindow) {
                // Check each preset synchronously, then use the same three
                // in-flight buffers as gameplay when measuring frame rate.
                if (testFrame < 64 || (testFrame - 63) % 120 == 0)
                    [cb waitUntilCompleted];
                if (cb.error) {
                    NSLog(@"%@", cb.error);
                    exit(3);
                }
                if (!testFrame) {
                    initialWidth = target.width;
                    initialHeight = target.height;
                }
                if (target.width != initialWidth || target.height != initialHeight ||
                    engine.image.width < 500 || engine.image.height < 300)
                    exit(4);
                if (((CAMetalLayer *)view.layer).displaySyncEnabled != game.vsync ||
                    !view.paused || (screenLink != nil) != game.vsync)
                    exit(7);
                ++testFrame;
                if (testFrame <= 64 && testFrame % 8 == 0) {
                    fprintf(stderr, "frame %d quality %d scene %lu x %lu window %lu x %lu\n", testFrame,
                            game.quality, engine.image.width, engine.image.height, target.width,
                            target.height);
                } else if (testFrame > 64) {
                    int phase = (testFrame - 64) % 120;
                    if (phase == 10) {
                        syncTestStart = CACurrentMediaTime();
                        testPresented = presented;
                    }
                    if (phase == 0) {
                        if (presented == testPresented)
                            exit(9);
                        fprintf(stderr,
                                "VSync %s, display %ld Hz, covered %d, %.1f renders/s, %lu presentations "
                                "requested over 110 frames\n",
                                game.vsync ? "On" : "Off", (long)view.preferredFramesPerSecond, covered,
                                110 / (CACurrentMediaTime() - syncTestStart), presented - testPresented);
                        if (testFrame == 424)
                            [NSApp terminate:nil];
                    }
                }
            }
            if (testingWindow) {
                if (live.route >= 0 && covered)
                    live.concealed++;
                if (live.allowOccluded) {
                    [cb waitUntilCompleted];
                    if (cb.error) {
                        NSLog(@"%@", cb.error);
                        exit(3);
                    }
                }
                live.count++;
            }
        }
        [self queueFrameAfter:target ? 0 : 16 * NSEC_PER_MSEC];
    }
}
@end
int run() {
    NSApplication *app = [NSApplication sharedApplication];
    [app setActivationPolicy:NSApplicationActivationPolicyRegular];
    Host *host = [Host new];
    app.delegate = host;
    [app run];
    return 0;
}
