#include "../src/Scenery.hpp"
#include <cassert>
void inputs() {
    Game g;
    g.car = 1;
    g.start();
    g.act(ShiftUp);
    assert(g.gear == 1);
    g.in.clutch = true;
    g.act(ShiftUp);
    assert(g.gear == 2);
    g.act(ShiftDown);
    assert(g.gear == 1);
    g.in.clutch = false;
    g.in.gas = 1;
    for (int i = 0; i < 600; i++)
        g.tick(1.f / 120);
    assert(g.speed > 13 && g.speed < 16);
    g.in.gas = 0;
    g.in.brake = 1;
    for (int i = 0; i < 500; i++)
        g.tick(1.f / 120);
    assert(g.speed < 0);
    g.act(Camera);
    assert(g.cockpit);
    g.act(ToggleMap);
    assert(g.screen == Map);
    g.act(Back);
    assert(g.screen == Drive);
    g.act(Back);
    assert(g.screen == Pause);
    g.act(Back);
    assert(g.screen == Drive);
}
void clutchKeepsDrive() {
    constexpr float dt = 1.f / 120;
    Game g;
    g.traffic = 0;
    g.track = Freeway;
    for (int car = 0; car < CarCount; car++) {
        g.car = car;
        g.manual[car] = true;
        for (int gear = 1; gear <= g.spec().gears; gear++) {
            g.start();
            g.in = {};
            g.gear = gear;
            g.speed = gear == 1 ? 0 : .61f * g.spec().tops[gear - 1];
            Game baseline = g;
            for (int i = 0; i < 155; i++) {
                g.in.gas = baseline.in.gas = i < 100 ? 1.f : 0.f;
                g.in.clutch = i >= 4 && i < 140;
                g.tick(dt);
                baseline.tick(dt);
                assert(g.gear == gear && g.shift == 0);
                assert(g.rpm == baseline.rpm && g.speed == baseline.speed);
                if (i == 72)
                    assert(g.speed > 0);
            }
        }
        // Keep holding the button through a valid upshift and a subsequent
        // downshift. Torque comes back even before the clutch is released.
        g.start();
        g.in = {};
        g.speed = 9;
        g.in.gas = 1;
        g.in.clutch = true;
        g.act(ShiftUp);
        assert(g.gear == 2 && g.shift > 0);
        for (int i = 0; i < 42; i++)
            g.tick(dt);
        assert(g.gear == 2 && g.rpm > 950 && g.speed > 9 && g.shift == 0);
        g.act(ShiftDown);
        assert(g.gear == 1);
        g.in.clutch = false;
        g.act(ShiftUp);
        assert(g.gear == 1);
    }
    printf("Clutch held and released under power and coasting in all forward gears. RPM and speed matched "
           "baseline.\n");
}
void dynamicsAndMap() {
    Game g;
    g.traffic = 0;
    // A Free Drive route must be reachable from the coast without fast travel.
    bool joined[RouteCount] = {};
    joined[Coast] = true;
    for (int pass = 0; pass < RouteCount; pass++)
        for (int a = 0; a < RouteCount; a++)
            if (joined[a])
                for (int b = 0; b < RouteCount; b++)
                    if (!joined[b]) {
                        for (auto p : g.w.roads[a].pts)
                            if (g.w.nearPoint(p, b).dist < 2.1f) {
                                joined[b] = true;
                                break;
                            }
                    }
    for (bool j : joined)
        assert(j);
    g.track = Freeway;
    constexpr float dt = 1.f / 120;
    for (int car = 0; car < CarCount; car++) {
        g.car = car;
        for (bool manual : {false, true}) {
            g.manual[car] = manual;
            g.in = {};
            g.start();
            g.gear = 2;
            g.speed = g.spec().tops[0] + 1;
            g.in.clutch = manual;
            g.act(ShiftDown);
            assert(g.gear == 2);
            g.speed = 12;
            g.act(ShiftDown);
            assert(g.gear == 1);
            g.act(ShiftUp);
            assert(g.gear == 2);
            g.in.clutch = false;
            for (int i = 0; i < 410; i++)
                g.tick(dt);
            assert(g.gear == 2);
            for (int i = 0; i < 40; i++)
                g.tick(dt);
            assert(g.gear == (manual ? 2 : 1));
        }
        g.manual[car] = false;
        g.in = {};
        g.start();
        g.in.gas = 1;
        float target = car == 0 || car == 2 ? 180 : 60;
        int steps = 0;
        while (g.speed * 2.237f < target && ++steps < 4800) {
            g.tick(dt);
            if (steps % 60 == 0) {
                g.pos = g.route().at(50);
                g.yaw = heading(g.route().forward(50));
            }
        }
        assert(steps < 4800);
        printf("%s %.0f mph in %.2fs", g.spec().make, target, steps * dt);
        for (int i = 0; i < 6000; i++) {
            if (i % 60 == 0) {
                g.pos = g.route().at(50);
                g.yaw = heading(g.route().forward(50));
            }
            g.tick(dt);
            assert(g.speed <= g.spec().vmax + .0001f);
        }
        printf(", limiter %.2f of %.2f", g.speed, g.spec().vmax);
        assert(g.speed >= g.spec().vmax - .05f);
        g.in = {};
        g.start();
        g.gear = g.spec().gears;
        g.speed = mph(100);
        g.in.turn = 1;
        for (int i = 0; i < 20; i++)
            g.tick(dt);
        assert(g.steer > .95f);
        g.in.turn = -1;
        for (int i = 0; i < 28; i++)
            g.tick(dt);
        assert(g.steer < -.95f);
        g.in = {};
        g.start();
        g.gear = g.spec().gears;
        g.speed = mph(100);
        g.in.gas = 1;
        g.in.brake = 1;
        steps = 0;
        // For dv/dt = -(a+b*v²), the exact flat-road stopping time is
        // atan(v*sqrt(b/a))/sqrt(a*b). Each model has its own braking curve.
        auto tyre = trackTunes[car];
        float a = tyre.brake, b = tyre.brakeAero / (75.f * 75.f);
        float expected = atanf(g.speed * sqrtf(b / a)) / sqrtf(a * b);
        while (g.speed > 0 && ++steps < 600)
            g.tick(dt);
        assert(g.speed == 0 && fabsf(steps * dt - expected) < .012f);
        printf(", 100 mph to 0 in %.2fs\n", steps * dt);
        g.in.gas = 0;
        for (int i = 0; i < 44; i++)
            g.tick(dt);
        assert(g.speed == 0);
        for (int i = 0; i < 20; i++)
            g.tick(dt);
        assert(g.speed < 0);
    }
}
void grassPenalty() {
    Game g;
    g.track = RouteCount + 2;
    g.mode = 2;
    auto coast = [&](float edge) {
        g.start();
        g.countdown = 0;
        g.spawn(150, g.route().w + edge);
        g.speed = 45;
        g.gear = 3;
        g.gate = 3;
        for (int i = 0; i < 240; i++) {
            // Isolate surface resistance from changes in steering and curvature.
            g.pos = g.route().at(150) + side(g.route().forward(150)) * (g.route().w + edge);
            g.tick(1.f / 120);
        }
        return g.speed;
    };
    float road = coast(-3), grass = coast(2);
    printf("Two seconds coasting, road %.2f m/s, grass %.2f m/s\n", road, grass);
    assert(road > grass && road - grass < 6 && grass > 34);
}
int main() {
    grassPenalty();
    clutchKeepsDrive();
    dynamicsAndMap();
    inputs();
    int failed = 0;
    Game g;
    Scenery scenery;
    scenery.build(g.w);
    g.start();
    g.track = Freeway;
    g.spawn(100, g.route().w - 1.3f);
    g.yaw = 1.47f;
    g.speed = 31;
    for (int i = 0; i < 8; i++)
        g.tick(1.f / 120);
    assert(g.speed < 20 && g.hit.dist < g.route().w);
    g.mode = 1;
    float prior = 0;
    for (int level = 0; level < difficultyCount; level++) {
        g.level = level;
        g.start();
        for (int j = 0; j < 1800; j++)
            g.tick(1.f / 120);
        assert(g.bots.size() == rivals && g.bots[0].d > prior);
        prior = g.bots[0].d;
    }
    g.level = 1;
    for (int mode = 1; mode <= 2; mode++)
        for (int i = 0; i < trackCount; i++)
            for (int car : {RS, Miata, LaFerrari}) {
                g.in = {};
                g.mode = mode;
                g.car = car;
                g.track = i;
                // Include continuous three-lap runs with traffic at the GP venue.
                g.laps = mode == 1 && i == ringTrack - 1 ? 3 : 1;
                g.start();
                auto &r = g.route();
                float worst = 0;
                for (int k = 0; k < 120 * 810 && g.screen == Drive; k++) {
                    auto h = g.w.nearPoint(g.pos, i);
                    float speed = g.speed;
                    float look = h.d + max(speed * .49f, 5.f);
                    P aim = r.at(look) + side(r.forward(look)) * r.lateral(look) * .84f;
                    float a = wrap(heading(aim - g.pos) - g.yaw);
                    float rate = g.steeringRate(speed);
                    float turn = clamp(a / max(.08f, rate * .32f), -1.f, 1.f);
                    g.in.turn = copysignf((sqrtf(.84f * .84f + .64f * fabsf(turn)) - .84f) / .32f, turn);
                    float goal = min(g.spec().vmax, g.grid.guide.target(r, h.d) * .88f);
                    g.in.gas = sat(goal - speed + .35f);
                    g.in.brake = sat(speed - goal);
                    if (g.stick()) {
                        g.in.clutch = true;
                        if (g.rpm > g.spec().redline * .94f && g.gear < g.spec().gears)
                            g.act(ShiftUp);
                        else if (g.gear > 1 && speed < .7f * g.spec().tops[g.gear - 2])
                            g.act(ShiftDown);
                        g.in.clutch = false;
                    }
                    g.tick(1.f / 120);
                    worst = max(worst, h.dist);
                }
                printf("%s / %s / %s  %d / %d   %.2fs  worst deviation %.1fm\n", modes[mode], g.spec().model,
                       r.name, g.gate, g.gates(), g.elapsed, worst);
                if (g.screen != Results || g.best[car][i] > g.elapsed)
                    failed++;
            }
    return failed;
}
