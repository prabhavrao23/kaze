#pragma once
#include "pilot.hpp"
// Render the real HUD on a driven race, then let every AI car complete.
int timingPreview() {
    game.mode = 1;
    game.track = RouteCount + 2;
    game.level = 7;
    game.ghosting = 1;
    game.laps = 3;
    game.showTiming = true;
    game.start();
    game.countdown = 0;
    engine.setup(game, MTLCreateSystemDefaultDevice(), shader());
    auto target = engine.texture(1600, 900, true);
    auto capture = [&](NSString *name) {
        auto cb = engine.draw(game, target);
        [cb waitUntilCompleted];
        if (cb.error) return false;
        snap(target, name);
        return true;
    };
    for (int i = 0; i < 120*500 && game.screen == Drive; ++i) {
        pilot(game, 1.04f);
        game.tick(1.f/120);
        if (i == 440 && !capture(@"timing.png")) return 1;
    }
    if (game.screen != Results) return 2;
    for (int i = 0; i < 800 && !game.fieldDone; ++i) game.tick(1.f/120);
    return !game.fieldDone || !capture(@"results.png");
}

// Run the two halves in separate processes. This never selects the player's domain.
int settingsCheck(const char *phase, const char *run) {
    NSString *suite = [@"local.kaze.test." stringByAppendingString:@(run)];
    NSUserDefaults *store = [[NSUserDefaults alloc] initWithSuiteName:suite];
    Host *host = [Host new];
    [host loadPreferences:store];
    constexpr int course = RouteCount + 2;
    if (!strcmp(phase, "write")) {
        game.car = E92;
        game.mode = 1;
        game.track = course;
        game.level = 7;
        game.laps = 3;
        game.traffic = 3;
        game.shiftMode(1);
        game.quality = 3;
        game.cockpit = game.showFPS = game.showTiming = true;
        game.metric = game.vsync = false;
        game.setVolume(35);
        game.muted = true;
        game.act(PowerMode);
        game.start();
        game.countdown = 0;
        game.elapsed = 122;
        game.gate = game.lapGates();
        game.spawn(game.gateDist() - .1f, 0);
        game.speed = 27;
        game.tick(1.f/120);
        assert(game.myTimes.done == 1 && game.screen == Drive);
        [host persistPreferences];
        return [store synchronize] ? 0 : 2;
    }
    assert(game.car == E92 && game.mode == 1 && game.track == course && game.laps == 3);
    assert(game.level == 7 && game.traffic == 3 && game.gearbox() == 1 && game.quality == 3);
    assert(game.cockpit && game.showFPS && game.showTiming && !game.metric && !game.vsync);
    assert(game.volume == 35 && game.muted && !game.boosted);
    game.mode = 2;
    game.start();
    assert(fabsf(game.best[E92][course] - 122.00833f) < .001f);
    assert(!game.alternateBest[E92][course] && !game.best[E92][course+1] && !game.best[RS][course]);
    [store removePersistentDomainForName:suite];
    puts("Garage, per-car shifting and first-lap race record restored in a new process.");
    return 0;
}
