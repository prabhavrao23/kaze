#include "Render.hpp"
Game game;
bool testingWindow = false;
Render engine;
NSString *shader() {
    return [NSString stringWithContentsOfFile:[[NSBundle mainBundle] pathForResource:@"Kaze" ofType:@"metal"]
                                     encoding:NSUTF8StringEncoding
                                        error:nil];
}
void snap(id<MTLTexture> tex, NSString *name) {
    int w = tex.width, h = tex.height;
    auto rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
                                                       pixelsWide:w
                                                       pixelsHigh:h
                                                    bitsPerSample:8
                                                  samplesPerPixel:4
                                                         hasAlpha:YES
                                                         isPlanar:NO
                                                   colorSpaceName:NSDeviceRGBColorSpace
                                                     bitmapFormat:NSBitmapFormatAlphaNonpremultiplied
                                                      bytesPerRow:w * 4
                                                     bitsPerPixel:32];
    [tex getBytes:rep.bitmapData bytesPerRow:w * 4 fromRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0];
    for (int i = 0; i < w * h; i++) {
        auto data = rep.bitmapData + 4 * i;
        swap(data[0], data[2]);
        data[3] = 255;
    }
    if ([NSProcessInfo.processInfo.arguments containsObject:@"--jpeg"]) {
        NSString *dest = [name.stringByDeletingPathExtension stringByAppendingPathExtension:@"jpg"];
        [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{
            NSImageCompressionFactor : @.95
        }] writeToFile:dest atomically:YES];
    } else {
        [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:name
                                                                                atomically:YES];
    }
}
int test() {
    engine.setup(game, MTLCreateSystemDefaultDevice(), shader());
    auto target = engine.texture(2560, 1440, true);
    constexpr int extras = 22 + venueCount + CarCount;
    for (int i = 0; i < extras + 12 + 2 * CarCount + 1; i++)
        @autoreleasepool {
            if (i == 1) {
                game.start();
                game.speed = 42;
                game.rpm = 7425;
                game.gear = 3;
            }
            if (i == 2) {
                game.cockpit = true;
                game.steer = .38;
            }
            if (i == 3) {
                game.cockpit = false;
                game.mode = 1;
                game.car = 2;
                game.track = 2;
                game.start();
            }
            if (i == 4) {
                game.car = 1;
                game.track = 1;
                game.start();
                game.countdown = 0;
            }
            if (i == 5) {
                game.screen = Garage;
                game.car = 2;
            }
            if (i == 6) {
                game.start();
                game.screen = Help;
            }
            if (i == 7) {
                game.mode = 0;
                game.track = Coast;
                game.start();
                game.act(ToggleMap);
            }
            if (i == 8) {
                game.mode = 0;
                game.track = 0;
                game.start();
                game.spawn(190, -2.4);
                game.speed = 65;
                game.gear = 5;
                game.rpm = 7390;
            }
            if (i == 9) {
                game.track = Coast;
                game.start();
                game.spawn(68, -2.4);
            }
            if (i >= 10 && i < 16) {
                game.track = i - 10;
                game.in.clutch = game.track == Highlands;
                game.car = (i + 2) % 3;
                game.mode = 0;
                game.start();
                game.speed = game.car == 1 ? 37 : 54;
                game.gear = 4;
                game.rpm = game.speed / game.spec().tops[3] * game.spec().redline;
            }
            game.metric = i != 7 && i != 21 && i != 17 && i != 39;
            if (i >= 16 && i < extras) {
                game.mode = 1;
                game.laps = 2;
                game.level = 4;
                game.track = i < 22 ? ringTrack : RouteCount + (i - 22) % venueCount;
                game.car = i < 22 ? LaFerrari : i < 22 + venueCount ? (i - 22) + 3 : i - 22 - venueCount;
                game.quality = i >= 22 && i < 22 + venueCount ? (i - 22) % 4 : 3;
                game.cockpit = i == 18;
                game.start();
                if (i == 20 || i >= 22 + venueCount) {
                    game.screen = Garage;
                    game.row = 2;
                } else if (i != 17) {
                    float at = i == 21 ? 18610.f : i < 22 ? 2190.f : game.route().length * .18f;
                    game.gate = 1 + int(at / game.spacing());
                    game.progress = at;
                    game.spawn(at, -1.43);
                    game.speed = i == 21 ? 91 : 44;
                    game.gear = i == 21 ? 6 : 3;
                    game.rpm = game.speed / game.spec().tops[game.gear - 1] * game.spec().redline;
                    game.countdown = 0;
                    game.elapsed = at / 47;
                    game.steer = .24;
                    for (int j = 0; j < rivals; j++) {
                        auto &b = game.bots[j];
                        b.d = at + (j < 7 ? 14 + (6 - j) * 18 : -12 - (j - 7) * 23);
                        b.lane = j % 2 ? 2 : -1.4;
                        b.brake = j == 6;
                        game.locate(b);
                    }
                    if (i == 19)
                        game.act(ToggleMap);
                }
            }
            if (i >= extras) {
                int j = i - extras;
                game.in = {};
                game.quality = 3;
                game.mode = 0;
                game.track = Freeway;
                game.car = F82;
                game.line = 2;
                game.traffic = 0;
                game.level = 8;
                game.ghosting = 0;
                if (j >= 12) {
                    game.car = (j - 12 - (j > 12 + CarCount)) % CarCount;
                    game.row = 0;
                    game.screen = Garage;
                    game.inspecting = j != 12 + CarCount;
                    game.showroom = j < 12 + CarCount ? 1.55f : 0;
                    game.showFPS = j == 12 + CarCount;
                    if (j == 12 + CarCount) {
                        game.start();
                        game.act(Back);
                        game.row = game.pauseRows() - 3;
                    }
                } else if (j == 0) {
                    game.screen = Garage;
                    game.setting = 11;
                    game.ghosting = 2;
                    game.act(Configure);
                } else if (j == 1 || j == 2) {
                    game.start();
                    game.spawn(j == 1 ? 407 : 515, -3.7);
                    game.speed = 54;
                    game.gear = 5;
                    game.rpm = 5770;
                } else if (j == 3 || j == 4) {
                    game.car = E92;
                    game.start();
                    game.spawn(93, -4);
                    if (j == 3) {
                        game.speed = 21;
                        game.gear = 3;
                    }
                    game.in.gas = 1;
                    for (int n = 0; n < (j == 3 ? 84 : 225); n++) {
                        if (j == 3) {
                            game.in.turn = n < 31 ? .94f : -.39f;
                            game.in.hand = n < 25;
                        } else
                            game.in.hand = true;
                        game.tick(1.f / 120);
                    }
                } else if (j == 5 || j == 6 || j == 7) {
                    game.mode = 1;
                    game.track = RouteCount + 2;
                    game.car = RS;
                    game.ghosting = j == 5 ? 2 : 0;
                    game.start();
                    game.countdown = 0;
                    game.in.gas = 1;
                    for (int n = 0; n < (j == 5 ? 365 : j == 6 ? 905 : 1170); n++)
                        game.tick(1.f / 120);
                } else if (j == 8) {
                    game.start();
                    game.damageMode = 2;
                    game.damage = .94f;
                    game.dent = {0, -1};
                    game.orbit = .55f;
                } else if (j == 9) {
                    game.screen = Garage;
                    game.row = 0;
                } else {
                    game.mode = 1;
                    game.track = ringTrack;
                    game.start();
                    game.countdown = 0;
                    game.line = j == 10 ? 1 : 2;
                    game.spawn(2190, -1.43);
                    game.progress = 2190;
                    game.gate = 1 + int(game.progress / game.spacing());
                    game.gear = 6;
                    game.speed = 65;
                    game.rpm = 6440;
                }
            }
            auto cb = engine.draw(game, target);
            [cb waitUntilCompleted];
            if (cb.error) {
                NSLog(@"%@", cb.error);
                return 1;
            }
            snap(target, [NSString stringWithFormat:@"frame%d.png", i]);
            if (i == 20 || i == extras + 12 + CarCount) {
                int row = game.row;
                bool fps = game.showFPS, sync = game.vsync;
                game.showFPS = false;
                game.vsync = game.screen == Pause;
                game.row = game.screen == Pause ? game.pauseSyncRow() : Game::syncRow;
                auto preview = engine.draw(game, target);
                [preview waitUntilCompleted];
                if (preview.error)
                    return 1;
                snap(target, game.screen == Pause ? @"vsync-pause.png" : @"vsync-garage.png");
                game.row = row;
                game.vsync = sync;
                game.showFPS = fps;
            }
        }
    for (int pass : {int(Coast), ringTrack, int(RouteCount) + 2}) {
        game.quality = 2;
        game.laps = 1;
        game.track = pass;
        game.mode = pass >= RouteCount;
        game.traffic = 3;
        game.car = 0;
        game.start();
        game.countdown = 0;
        double t = CACurrentMediaTime();
        vector<double> durations;
        id<MTLCommandBuffer> ring[3];
        const int n = 180;
        for (int i = 0; i < n + 3; i++)
            @autoreleasepool {
                if (i >= 3) {
                    auto b = ring[i % 3];
                    [b waitUntilCompleted];
                    if (b.error) {
                        NSLog(@"%@", b.error);
                        return 1;
                    }
                    durations.push_back((b.GPUEndTime - b.GPUStartTime) * 1000);
                }
                if (i >= n)
                    continue;
                float dist = game.route().length * i / n;
                game.spawn(dist, -2);
                game.progress = dist;
                game.gate = 1 + int(float(game.gates()) * i / n);
                game.cockpit = (i % 60 > 39);
                game.speed = 47;
                game.gear = 4;
                game.tick(1.f / 120);
                game.tick(1.f / 120);
                ring[i % 3] = engine.draw(game, target);
            }
        double wall = CACurrentMediaTime() - t;
        sort(durations.begin(), durations.end());
        fprintf(stderr,
                "%s  1440p, %d frames  %.1f fps offscreen  GPU median %.2f ms  p95 %.2f ms  max %.2f ms\n",
                game.route().name, n, n / wall, durations[n / 2], durations[n * 95 / 100], durations.back());
    }
    return 0;
}
#include "../tests/pace.hpp"
#include "../tests/city.hpp"
#include "../tests/baydrive.hpp"
#include "App.hpp"
#include "../tests/inputs.hpp"
#include "../tests/timing.hpp"
int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc == 4 && !strcmp(argv[1], "--settings-check"))
            return settingsCheck(argv[2], argv[3]);
        if (argc > 1 && !strcmp(argv[1], "--timing-preview")) return timingPreview();
        if (argc > 1 && !strcmp(argv[1], "--pace"))
            return pacedTest();
        if (argc > 1 && !strcmp(argv[1], "--ultra-pace"))
            return pacedTest(3);
        if (argc > 1 && !strcmp(argv[1], "--bay-drive"))
            return runBay();
        if (argc > 1 && !strcmp(argv[1], "--city-check"))
            return cityTest(argc > 2 && !strcmp(argv[2], "--sweep"));
        if (argc > 1 && !strcmp(argv[1], "--inputs"))
            return checkInputs();
        if (argc > 1 && !strcmp(argv[1], "--test"))
            return test();
        if (argc > 1 && !strcmp(argv[1], "--smoke")) {
            testingWindow = true;
            live.allowOccluded = argc > 2 && !strcmp(argv[2], "--allow-occluded");
            game.muted = true;
            // End gracefully even if the user leaves the test window minimised.
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 55 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
              fprintf(stderr, "Live test timed out waiting for a visible window.\n");
              exit(2);
            });
        }
        return run();
    }
}
