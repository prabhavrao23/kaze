#pragma once
// Measure frames through MTKView at the actual window resolution. MTKView can
// stop presenting while a window is hidden, so require 3 visible seconds per route
// by default. For automated sessions count concealed submissions separately.
struct LiveRun {
    bool allowOccluded = false;
    int concealed = 0;
    int route = -1, count = 0;
    double seconds = 0, elapsed = 0, hiddenSince = 0, hidden = 0;
    int total = 0;
    void occluded() {
        if (!hiddenSince)
            hiddenSince = CACurrentMediaTime();
    }
    void step(double dt) {
        if (hiddenSince) {
            hidden += CACurrentMediaTime() - hiddenSince;
            hiddenSince = 0;
        }
        seconds += dt;
        if (route < 0 && seconds < 1.5)
            return;
        if (route >= 0 && seconds < 3) {
            if (seconds >= 1.5 && !game.cockpit)
                controls.key(8, true);
            return;
        }
        if (route >= 0) {
            total += count;
            elapsed += seconds;
            fprintf(stderr, "%s   %d frames over %.3fs   %.2f fps   %lux%lu\n", game.route().name, count,
                    seconds, count / seconds, engine.zbuffer.width, engine.zbuffer.height);
        } else {
            fprintf(stderr, "Heavy traffic, both cameras. Audio running: %d\n", motor.audio.running);
        }
        if (++route == RouteCount) {
            fprintf(stderr,
                    "Overall %.2f submissions/s in %.3fs. %d of %d driving frames occluded. %.3fs paused.\n",
                    total / elapsed, elapsed, concealed, total, hidden);
            if (!total || !motor.audio.running || engine.fps <= 0)
                exit(5);
            [NSApp terminate:nil];
            return;
        }
        seconds = 0;
        count = 0;
        game.traffic = 3;
        game.track = route;
        game.car = route % 3;
        game.manual[game.car] = false;
        game.cockpit = false;
        game.start();
        controls.key(13, true);
        game.showFPS = true;
    }
} live;
