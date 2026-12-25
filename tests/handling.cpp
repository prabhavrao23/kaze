#include "../src/Scenery.hpp"
#include <cassert>

constexpr float dt = 1.f / 120;
void advanceCar(Game &g, int frames) {
    for (int j = 0; j < frames; j++)
        g.tick(dt);
}
void limits(Game &g) {
    g.mode = 2;
    g.car = RS;
    int checks = 0;
    for (int track = 0; track < trackCount; track++) {
        g.track = track;
        g.start();
        g.countdown = 0;
        auto &r = g.route();
        for (int marker = 1; marker <= g.lapGates(); marker++) {
            for (float sign : {-1.f, 1.f}) {
                g.screen = Drive;
                g.gate = marker;
                g.progress = g.gateDist() - .4f;
                P center = r.at(g.gateDist()), f = r.forward(g.gateDist());
                g.yaw = heading(f);
                g.speed = 72;
                float boundary = g.flagOffset() + g.spec().width;
                for (float offset : {0.f, g.flagOffset(), boundary - .02f, boundary + .02f, r.w + 4.85f}) {
                    P at = center + side(f) * (sign * offset);
                    assert(g.throughGate(at - f * .41f, at + f * .31f) == (offset < boundary));
                    ++checks;
                }
                assert(!g.throughGate(center + f * .31f, center - f * .25f));
                assert(!g.throughGate(center + f * .3f, center + f * .6f));
                g.spawn(g.progress, sign * r.w * .64f);
                g.speed = 72;
                g.gear = 6;
                for (int n = 0; n < 5 && g.gate == marker && g.screen == Drive; n++)
                    g.tick(dt);
                assert(g.gate == marker + 1 || g.screen == Results);
            }
        }
    }
    g.track = Freeway;
    g.start();
    g.countdown = 0;
    g.spawn(g.gateDist() + 17, 0);
    g.tick(dt);
    assert(g.gate == 1);
    g.spawn(g.gateDist() + .02f, 0);
    g.speed = -5;
    g.tick(dt);
    assert(g.gate == 1);
    g.spawn(g.gateDist() - .1f, 0);
    g.speed = 24;
    g.tick(dt);
    assert(g.gate == 2);
    g.spawn(g.gateDist() + 2 * g.spacing(), 0);
    advanceCar(g, 180);
    assert(g.gate == 2 && g.elapsed > 3.3f && g.progress < g.gateDist() - .95f * g.spacing());
    printf("%d flag crossings, missed rejoin, reverse and shortcut checks passed.\n", checks);
}
void collisions(Game &g) {
    g.car = F82;
    g.track = Freeway;
    g.traffic = 0;
    for (int mode : {0, 1})
        for (int damage : {0, 1, 2})
            for (bool oncoming : {false, true}) {
                g.mode = mode;
                g.damageMode = damage;
                g.start();
                g.countdown = 0;
                if (!mode)
                    g.bots.resize(1);
                else
                    for (auto &a : g.bots)
                        a.d = g.finish() + 500;
                auto &b = g.bots[0];
                b.d = 107;
                b.lane = 0;
                b.type = GR86;
                b.road = Freeway;
                b.speed = oncoming ? -20 : 15;
                b.cruise = b.speed;
                g.locate(b);
                g.spawn(100, 0);
                g.speed = 67;
                g.gear = 6;
                g.progress = 100;
                for (int i = 0; i < 15 && g.impact <= 0; i++)
                    g.tick(dt);
                assert(g.speed == 0 && g.impact > 0 && g.stopTime > 0 && g.score == 0);
                assert(g.notice == "HEAVY IMPACT");
                assert(damage ? g.damage > .55f && b.damage > .55f : g.damage == 0 && b.damage == 0);
            }
    for (int mode : {0, 1})
        for (float side : {-1.f, 1.f})
            for (float ahead : {-20.f, 15.f}) {
                float previous = 0;
                for (float lane : {1.05f, 1.35f, 1.65f, 1.80f}) {
                    g.mode = mode;
                    g.start();
                    g.countdown = 0;
                    if (!mode)
                        g.bots.resize(1);
                    else
                        for (auto &a : g.bots)
                            a.d = g.finish() + 500;
                    auto &b = g.bots[0];
                    b.d = 106;
                    b.road = Freeway;
                    b.lane = side * lane;
                    b.type = GR86;
                    b.speed = b.cruise = ahead;
                    b.wait = 1;
                    g.locate(b);
                    g.spawn(100, 0);
                    g.progress = 100;
                    g.speed = 67;
                    g.gear = 7;
                    advanceCar(g, 32);
                    assert(g.stopTime == 0 && g.speed > 12 && g.speed >= previous - .5f);
                    assert(g.damage > 0 && g.notice.find("NEAR MISS") == string::npos);
                    if (lane >= 1.65f)
                        assert(g.speed > 54 && g.damage < .25f);
                    previous = g.speed;
                }
            }
    puts("32 off-center impacts in races and free drive preserve speed on narrow scrapes.");
    g.mode = 0;
    g.start();
    g.bots.resize(1);
    auto &b = g.bots[0];
    b.d = 106;
    b.road = Freeway;
    b.lane = 2.55f;
    b.type = GR86;
    b.speed = b.cruise = 10;
    g.spawn(100, 0);
    g.speed = 63;
    g.gear = 6;
    g.locate(b);
    advanceCar(g, 30);
    assert(g.speed > 60 && g.damage == 0 && g.score >= 350);
    g.bots.clear();
    g.spawn(100, g.route().w - 1.f);
    g.speed = 60;
    g.gear = 5;
    g.yaw = .117;
    advanceCar(g, 20);
    assert(g.speed > 53);
    g.spawn(100, g.route().w - 2);
    g.speed = 60;
    g.gear = 5;
    g.yaw = kPi * .5f;
    advanceCar(g, 12);
    assert(g.speed == 0);
    puts("Direct hits in free drive and races, all damage modes, passing and barriers OK.");
}
void ghosting(Game &g) {
    g.mode = 1;
    g.track = Freeway;
    g.car = RS;
    for (int mode : {1, 2}) {
        g.ghosting = mode;
        g.start();
        g.countdown = 0;
        for (auto &a : g.bots)
            a.d = g.finish() + 500;
        auto &b = g.bots[0];
        b.d = 106;
        b.lane = 0;
        b.wait = 10;
        g.locate(b);
        g.spawn(100, 0);
        g.speed = 63;
        g.gear = 6;
        g.progress = 100;
        g.elapsed = 24.93f;
        advanceCar(g, 13);
        assert(b.phased && g.speed > 60 && g.impact <= 0);
        advanceCar(g, 19);
        assert(b.phased == (mode == 1) && g.speed > 60 && g.impact <= 0);
    }
    g.ghosting = 0;
    puts("Race ghosting, timed expiry and safe overlap release OK.");
}
void effects(Game &g) {
    g.mode = 0;
    g.track = Freeway;
    g.car = E92;
    g.start();
    g.in = {};
    g.in.gas = g.in.brake = 1;
    advanceCar(g, 100);
    assert(g.tires.burn == 0 && g.speed == 0);
    g.in.brake = 0;
    g.in.hand = true;
    advanceCar(g, 160);
    assert(g.tires.spin > .9f && g.speed == 0 && g.rpm > 6900 && g.skids.size() >= 2 && !g.smoke.empty());
    g.in.hand = false;
    advanceCar(g, 120);
    assert(g.speed > 6 && g.tires.spin < .15f);
    for (float sign : {-1.f, 1.f}) {
        g.start();
        g.spawn(95, 0);
        g.speed = 21;
        g.gear = 3;
        g.in.turn = sign;
        g.in.hand = true;
        advanceCar(g, 27);
        assert(g.slip * sign > .24f);
        g.in.turn = -sign * .41f;
        g.in.hand = false;
        advanceCar(g, 78);
        assert(g.slip * sign > .28f && !g.smoke.empty());
        g.in.turn = 0;
        g.in.gas = 0;
        advanceCar(g, 90);
        assert(fabsf(g.slip) < .09f);
        g.in.gas = 1;
    }
    g.in = {};
    for (auto &bore : tunnels) {
        g.track = bore.road;
        g.start();
        for (float d = bore.start - 10; d < bore.end + 15; d += 9) {
            g.spawn(d, 0);
            assert(g.hit.r == bore.road);
            if (d > bore.start + 12 && d < bore.end - 12) {
                assert(g.tunnelBlend() > .99f);
                assert(g.w.rails[bore.road][int(d / g.route().step)] == 3);
            }
            if (!bore.contains(bore.road, d))
                assert(!g.tunnelBlend());
        }
    }
    puts("Burnout, drift in both directions, countersteer, grip recovery and seven tunnel zones OK.");
}
void assists(Game &g) {
    g.screen = Garage;
    g.act(Configure);
    assert(g.screen == Difficulty);
    for (int i = 0; i < g.settingCount; i++) {
        assert(g.setting == i);
        for (int j = 0; j < g.counts[i]; j++) {
            int old = g.value(i);
            g.act(Right);
            assert(g.value(i) == (old + 1) % g.counts[i] && g.choice(i));
        }
        g.act(Next);
    }
    assert(g.setting == 0);
    g.setting = 1;
    g.preset = 0;
    g.adjust(1);
    assert(g.steering == 0 && g.braking == 0 && g.gearbox() == 0);
    g.adjust(-1);
    g.adjust(-1);
    assert(g.steering == 3 && g.line == 2 && g.gearbox() == 2 && g.rewindOff);
    g.setting = 7;
    g.adjust(1);
    assert(g.preset == 0 && g.line == 0);
    g.act(Back);
    for (int c = 0; c < CarCount; ++c) {
        g.car = c;
        for (int s = 0; s < 3; s++) {
            g.shiftMode(s);
            g.start();
            assert(g.spec().gears == (s ? cars[c].gears : automaticCars[c].gears));
            for (int j = 1; j < g.spec().gears; j++)
                assert(g.spec().tops[j] > g.spec().tops[j - 1]);
            assert(g.spec().tops[g.spec().gears - 1] >= g.spec().vmax);
            g.act(ShiftUp);
            assert(g.gear == (s == 2 ? 1 : 2));
            if (s == 2) {
                g.in.clutch = true;
                g.act(ShiftUp);
                g.in.clutch = false;
                assert(g.gear == 2);
            }
        }
    }
    g.car = Mustang;
    g.shiftMode(0);
    g.start();
    g.gear = 10;
    g.speed = 68;
    g.shiftMode(2);
    assert(g.gear == 6);
    puts("All menu choices, gear counts, plain manual, clutch and automatic OK.");
}
void rewindRace(Game &g) {
    g.mode = 1;
    g.track = Freeway;
    g.car = RS;
    g.shiftMode(0);
    g.in = {};
    g.start();
    g.countdown = 0;
    g.in.gas = 1;
    g.rewindOff = 0;
    advanceCar(g, 550);
    auto d = g.progress, time = g.elapsed, bot = g.bots[0].d;
    g.in.rewind = true;
    advanceCar(g, 150);
    assert(g.elapsed < time - 2 && g.progress < d - 10 && g.bots[0].d < bot - 10);
    assert(g.gate == 1 && g.history.size() < 60);
    g.in.rewind = false;
    advanceCar(g, 12);
    g.rewindOff = 1;
    g.in.rewind = true;
    float t = g.elapsed;
    advanceCar(g, 50);
    assert(g.elapsed > t + .3f);
    puts("Rewind restores race time, checkpoint, position and opponents. Disabled mode OK.");
}
void assistedLaps(Game &g) {
    g.mode = 2;
    g.car = RS;
    g.shiftMode(0);
    g.steering = 0;
    g.braking = 0;
    g.in = {};
    g.in.gas = 1;
    g.damageMode = 0;
    g.stability = 0;
    g.traction = 0;
    g.launchOff = 0;
    for (int t = 0; t < trackCount; t++) {
        g.track = t;
        g.start();
        g.countdown = 0;
        for (int n = 0; n < 120 * 900 && g.screen == Drive; n++) {
            g.tick(dt);
            assert(g.impact == 0 && g.hit.dist <= g.route().w + .8f);
        }
        assert(g.screen == Results);
    }
    puts("All 16 laps completed on assisted steering and braking without contact.");
}
int main() {
    Game g;
    limits(g);
    Scenery land;
    land.build(g.w);
    collisions(g);
    ghosting(g);
    effects(g);
    assists(g);
    rewindRace(g);
    assistedLaps(g);
}
