#include "../src/Drive.hpp"
#include <cassert>

// Test the racing policy independently of steering and input assistance.
void lapPace(Game &g) {
    g.mode = 1;
    g.car = RS;
    for (int t = 0; t < trackCount; t++) {
        g.track = t;
        const auto &r = g.route();
        printf("%-20s", r.name);
        int previous = 72001;
        float spread = 0;
        for (int level = 0; level < difficultyCount; level++) {
            g.level = level;
            g.start();
            assert(g.place == 8 && g.bots.size() == rivals);
            int first = 0, last = 0;
            for (int step = 0; step < 72000; step++) {
                g.grid.run(g.bots, r, 0, r.at(0), 0, 1.f / 60, g.finish(), false);
                if (step == 1500 && level == difficultyCount - 1) {
                    auto field = minmax_element(g.bots.begin(), g.bots.end(),
                                                [](auto &a, auto &b) { return a.d < b.d; });
                    spread = field.second->d - field.first->d;
                    assert(spread > gridSpacing * gridSize);
                }
                int count = 0;
                for (int i = 0; i < rivals; i++) {
                    auto &car = g.bots[i];
                    if (car.d >= g.finish()) {
                        count++;
                        continue;
                    }
                    assert(car.speed <= cars[car.type].vmax + .001f);
                    assert(fabsf(car.lane) + cars[car.type].width < r.w);
                    for (int j = 0; j < i; j++) {
                        auto &other = g.bots[j];
                        if (other.d < g.finish())
                            assert(fabsf(other.d - car.d) >= 4.05f || fabsf(other.lane - car.lane) >= 1.88f);
                    }
                }
                if (count && !first)
                    first = step;
                if (count == rivals) {
                    last = step;
                    break;
                }
            }
            assert(first && last && first < previous);
            printf(" %6.1fs", first / 60.f);
            previous = first;
        }
        printf("   span after 25s %.1fm  /  contacts resolved %d\n", spread, g.grid.corrections);
    }
}
void closeRace(Game &g) {
    g.mode = 1;
    g.car = Huracan;
    g.level = difficultyCount - 1;
    g.track = RouteCount + 2;
    g.start();
    auto &r = g.route();
    // A stationary player holds the racing line on the Monza straight.
    // The trailing driver should choose a side and safely complete the pass.
    for (int i = 0; i < rivals; i++)
        g.bots[i].d = 1000 + i * 135;
    auto &b = g.bots[0];
    b.d = 250;
    b.speed = 36;
    b.lane = 0;
    bool moved = false, alongside = false;
    for (int k = 0; k < 300; k++) {
        g.grid.run(g.bots, r, 293, r.at(293), 0, 1.f / 120, g.finish());
        if (fabsf(b.d - 293) < 4) {
            assert(fabsf(b.lane) > 1.94);
            moved = true;
        }
        if (g.grid.sideLeft || g.grid.sideRight)
            alongside = true;
    }
    assert(moved && alongside && b.d > 300);
    b.d = 355;
    b.lane = 0;
    b.speed = 34;
    g.grid.run(g.bots, r, 340, r.at(340), 42, 1.f / 120, g.finish());
    assert(g.grid.tow > .85);
    g.grid.run(g.bots, r, 365, r.at(365) + side(r.forward(365)) * 3, 42, 1.f / 120, g.finish());
    assert(g.grid.overtakes == 1 && g.grid.passFlash > 0 && g.grid.tow == 0);
    // A lapped driver is still physically present but has already lost
    // the position. There should be a warning, without a second pass credit.
    g.laps = 2;
    for (int j = 1; j < rivals; j++)
        g.bots[j].d += r.length;
    b.d = 401;
    b.lane = -2.4f;
    g.grid.run(g.bots, r, r.length + 400, r.at(400), 43, 1.f / 120, g.finish());
    assert(g.grid.sideLeft && g.grid.overtakes == 1);
    g.laps = 1;
    printf("Overtaking, proximity and slipstream checks passed.\n");
}
void movingPass(Game &g) {
    // Catch a slower driver without relying on a stopped obstacle to
    // trigger the pass. Hold a parallel lane until both bumpers clear.
    g.mode = 1;
    g.car = RS;
    g.level = difficultyCount - 1;
    g.track = Freeway;
    const auto &r = g.route();
    for (float lane : {-1.f, 1.f}) {
        g.start();
        for (int j = 1; j < rivals; j++)
            g.bots[j].d = g.finish() + 100;
        auto &b = g.bots[0];
        b.d = 180;
        b.speed = 45;
        b.ratio = 4;
        b.wait = 0;
        b.lane = lane;
        int sideChosen = 0;
        bool parallel = false;
        for (int step = 0; step < 600; ++step) {
            float front = 206 + 36 * (step / 120.f);
            P pos = r.at(front) + side(r.forward(front)) * lane;
            g.grid.run(g.bots, r, front, pos, 36, 1.f / 120, g.finish());
            if (b.passing == rivals) {
                int s = b.passSide;
                if (!sideChosen)
                    sideChosen = s;
                assert(sideChosen == s);
            }
            if (fabsf(b.d - front) < 4.8f) {
                assert(sideChosen && (b.lane - lane) * sideChosen > 2.12f);
                parallel = true;
            }
        }
        assert(parallel && b.d > 206 + 36 * 5 + 9 && g.grid.passes == 1);
    }
    puts("Moving passes maintained overlap clearance on both sides.");
}
void events(Game &g) {
    assert(g.screen == Garage);
    g.act(Next);
    g.act(Right);
    assert(g.mode == 1 && g.track == ringTrack && g.rowCount() == 10);
    assert(fabsf(g.route().length - 20832) < .1f);
    g.act(Next);
    g.act(Left);
    assert(g.track == ringTrack - 1 && g.route().length == 5148);
    g.act(Next);
    for (int j = 0; j < difficultyCount; j++) {
        int old = g.level;
        g.act(Right);
        assert(g.level == (old + 1) % difficultyCount);
    }
    g.row = 5;
    for (int j = 0; j < 4; j++) {
        int old = g.quality;
        g.act(Right);
        assert(g.quality == (old + 1) % 4);
    }
    g.act(Next);
    assert(g.row == Game::syncRow && g.vsync);
    g.act(Left);
    assert(!g.vsync && g.metric);
    g.act(Right);
    assert(g.vsync);
    g.act(Next);
    g.act(Left);
    assert(!g.metric && g.distanceLabel(1609.344f, true) == "1.00 MI");
    g.act(Next);
    g.act(Left);
    assert(g.laps == 3);
    g.act(Confirm);
    assert(g.bots.size() == 11);
    g.countdown = 0;
    g.spawn(g.spacing() * 3, 0);
    g.tick(1.f / 120);
    assert(g.gate == 1); // cannot jump successive gates
    g.recover();
    assert(g.elapsed >= 2 && g.progress == 0);
    // This test advances the clock and samples checkpoint planes directly.
    // Clear the grid to avoid teleporting onto a car on an earlier lap.
    for (auto &b : g.bots)
        b.d = g.finish() + 300;
    float best = 1e6;
    for (int i = 1; i <= g.gates(); i++) {
        assert(g.nextMarker() >= g.gate && g.nextMarker() <= g.lap() * g.lapGates());
        assert(g.lap() == 1 + (i - 1) / g.lapGates());
        g.spawn(g.gateDist() - .1f, 0);
        g.speed = 25;
        g.elapsed += g.lap() == 2 ? .9f : 1.15f;
        float start = g.lapStart;
        g.tick(1.f / 120);
        if (i % g.lapGates() == 0) {
            best = min(best, g.elapsed - start);
            assert(g.myTimes.done == i / g.lapGates());
            assert(g.best[g.car][g.track] == best && g.myTimes.fastest() == best);
        }
        if (i < g.gates())
            assert(g.screen == Drive && g.gate == i + 1);
    }
    assert(g.screen == Results && g.best[g.car][g.track] == best);
    g.act(Back);
    g.row = 1;
    g.act(Left);
    assert(!g.mode && g.track == Coast);
    g.row = 1;
    g.act(Left);
    assert(g.mode == 2 && g.lapCount() == 1 && g.track == ringTrack);
    g.act(Confirm);
    assert(g.bots.empty());
    puts("Menu, multiple laps, recovery, units and best-lap checks passed.");
}
void timedField() {
    Game g;
    g.mode = 1;
    g.laps = 3;
    g.track = RouteCount + 2;
    g.start();
    g.countdown = 0;
    for (int i = 0; i < 120 * 180; ++i)
        g.advanceField(1.f/120, (i+1)/120., false);
    for (auto &b : g.bots) assert(b.timing.done == 1);
    g.myTimes.cross(120);
    g.myTimes.cross(237);
    g.myTimes.cross(354);
    g.elapsed = g.finishClock = 354;
    g.screen = Results;
    // Give the remaining field the same simulated clock it had on track.
    for (int i = 180*120; i < 354*120; ++i)
        g.advanceField(1.f/120, (i+1)/120., false);
    for (int i = 0; i < 500 && !g.fieldDone; ++i) g.tick(1.f/120);
    assert(g.fieldDone);
    float previous = 0;
    for (int id : g.standings()) {
        auto &log = g.times(id);
        assert(log.done == 3 && log.total >= previous && log.fastest() > 80);
        assert(fabsf(accumulate(log.splits.begin(), log.splits.end(), 0.f) - log.total) < .001f);
        previous = log.total;
    }
    g.start();
    assert(!g.myTimes.done && !g.bots.front().timing.done);
}
int main() {
    timedField();
    Game g;
    events(g);
    g.laps = 1;
    closeRace(g);
    movingPass(g);
    lapPace(g);
}
