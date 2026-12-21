#pragma once
#include <mach/mach_time.h>
// Watch CPU submission and GPU completion together over a full paced minute.
// Wait for each frame to finish before the next interval, with no display dependency.
int pacedTest(int preset = 2) {
    game.quality = preset;
    engine.setup(game, MTLCreateSystemDefaultDevice(), shader());
    auto target = engine.texture(2560, 1440, true);
    constexpr int count = 600;
    mach_timebase_info_data_t rate;
    mach_timebase_info(&rate);
    uint64_t period = uint64_t(1e9 / 60 * rate.denom / rate.numer);
    double toMs = double(rate.numer) / rate.denom / 1.e6;
    int exceeded = 0;
    constexpr int roads[] = {Coast, Outback, City, ringTrack, RouteCount + 1, RouteCount + 2};
    for (int r : roads) {
        game.car = r >= RouteCount ? LaFerrari : r % 3;
        game.mode = r >= RouteCount;
        game.level = 4;
        game.track = r;
        game.traffic = 3;
        game.start();
        game.countdown = 0;
        auto warmup = engine.draw(game, target);
        [warmup waitUntilCompleted];
        if (warmup.error)
            return 1;
        vector<double> times;
        int late = 0;
        uint64_t next = mach_absolute_time();
        for (int i = 0; i < count; i++)
            @autoreleasepool {
                mach_wait_until(next);
                uint64_t begin = mach_absolute_time();
                // Rapidly sweep the entire route to vary visible geometry and traffic.
                float d = game.route().length * i / count;
                game.spawn(d, -2.42);
                if (game.mode) {
                    game.progress = d;
                    game.gate = 1 + int(d / game.spacing());
                    // Keep all eleven rivals near enough to render at every sample.
                    for (int j = 0; j < rivals; j++) {
                        auto &b = game.bots[j];
                        b.d = d + 12 * (j - 7.5f);
                        b.lane = j % 2 ? 1.3 : -1.3;
                        b.speed = 52;
                        game.locate(b);
                    }
                }
                game.speed = game.car == 1 ? 37 : 61;
                game.gear = game.car == 1 ? 4 : 5;
                game.cockpit = (i / 100) % 2;
                game.tick(1.f / 120);
                game.tick(1.f / 120);
                auto cmd = engine.draw(game, target);
                [cmd waitUntilCompleted];
                if (cmd.error) {
                    NSLog(@"%@", cmd.error);
                    return 1;
                }
                auto ticks = mach_absolute_time() - begin;
                times.push_back(ticks * toMs);
                if (ticks > period)
                    late++;
                next += period;
            }
        sort(times.begin(), times.end());
        fprintf(stderr,
                "%s, %d frames, CPU+GPU median %.2fms p95 %.2fms p99 %.2fms max %.2fms. Over budget %d\n",
                game.route().name, count, times[count / 2], times[count * 95 / 100], times[count * 99 / 100],
                times.back(), late);
        exceeded += late;
    }
    fprintf(stderr,
            "Paced 1440p %s with heavy traffic and full race grids, %d of %d frames completed within "
            "16.67ms.\n",
            preset == 3 ? "Ultra" : "High", count * int(size(roads)) - exceeded, count * int(size(roads)));
    return 0;
}
