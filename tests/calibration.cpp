#include "../src/Drive.hpp"
#include "pilot.hpp"
#include <cassert>

constexpr float dt = 1.f / 120;

// Start on the same straight in every mode. Remove all traffic, wakes,
// starting-grid offsets and different autopilot targets from this check.
void modesMatch(Game &g) {
    g.track = Freeway;
    g.traffic = 0;
    g.ghosting = 1;
    struct Sample {
        P pos;
        float v, yaw, slip;
        int gear;
    };
    vector<Sample> run;
    for (int car = 0; car < CarCount; car++) {
        g.car = car;
        g.shiftMode(0);
        run.clear();
        for (int mode = 0; mode < 3; mode++) {
            g.mode = mode;
            g.start();
            g.spawn(0, 0);
            g.countdown = 0;
            for (int n = 0; n < 600; n++) {
                g.in = {};
                g.in.gas = n < 405 ? 1 : n > 560 ? .72f : 0;
                g.in.brake = n >= 405 && n <= 500 ? .88f : 0;
                g.in.turn = n >= 348 && n < 500 ? .55f * sinf((n - 348) * kPi / 38) : 0;
                g.tick(dt);
                if (!mode)
                    run.push_back({g.pos, g.speed, g.yaw, g.slip, g.gear});
                auto &r = run[n];
                assert(g.gear == r.gear && simd_distance(g.pos, r.pos) < .001f &&
                       fabsf(g.speed - r.v) < .0001f && fabsf(g.yaw - r.yaw) < .0001f &&
                       fabsf(g.slip - r.slip) < .0001f);
            }
        }
    }
    printf("All %d cars matched for 600 input samples in Free Drive, race and time trial.\n", CarCount);
}

void referenceStops(Game &g) {
    g.mode = 2;
    g.track = Freeway;
    for (int car : {Miata, P1}) {
        g.car = car;
        g.shiftMode(0);
        g.start();
        g.countdown = 0;
        g.in = {};
        g.in.brake = 1;
        g.speed = car == Miata ? mph(88) : kmh(311);
        g.gear = car == Miata ? 3 : 7;
        int ticks = 0;
        P from = g.pos;
        float end = car == Miata ? mph(50) : kmh(280);
        while (g.speed > end && ticks < 500) {
            g.tick(dt);
            ticks++;
        }
        float seconds = ticks * dt, metres = simd_distance(g.pos, from);
        if (car == Miata)
            assert(seconds > .76f && seconds < .79f && metres > 23 && metres < 25);
        else
            assert(seconds > .26f && seconds < .40f && metres > 21 && metres < 34);
        printf("%s %s full brake %.3f seconds over %.1f metres\n", g.spec().model,
               car == Miata ? "88 to 50 mph" : "311 to 280 km/h", seconds, metres);
    }
}

void corner(Game &g, int car, int track, float start, float end, float vIn, float vMin, float vExit) {
    g.car = car;
    g.track = track;
    g.mode = 2;
    g.shiftMode(0);
    g.start();
    g.countdown = 0;
    float factor = car == Miata ? 1 / .44704f : 3.6f;
    float entry = 0, low = 500, exit = 0, entryD = 0, apex = 0, from = 0, to = 0;
    int brake = -1, apexAt = -1;
    const auto &r = g.route();
    for (int n = 0; n < 120 * 130; n++) {
        pilot(g);
        if (g.progress >= start && g.progress < end) {
            if (brake < 0 && g.in.brake > .04f) {
                brake = n;
                entryD = g.progress;
                entry = g.speed * factor;
                from = r.lateral(entryD);
            }
            if (g.speed * factor < low) {
                apexAt = n;
                apex = g.progress;
                low = g.speed * factor;
                to = r.lateral(apex);
            }
        }
        if (n == apexAt + 240 && apexAt >= 0 && g.progress >= end) {
            exit = g.speed * factor;
            break;
        }
        g.tick(dt);
        assert(!(g.impact > 0) && g.screen == Drive);
    }
    printf("%s %s brake %.0fm %.1f / minimum %.0fm %.1f after %.2fs / +2s %.1f %s, lateral %.1fm to %.1fm\n",
           g.spec().model, r.name, entryD, entry, apex, low, (apexAt - brake) * dt, exit,
           car == Miata ? "mph" : "km/h", from, to);
    assert(brake >= 0 && brake < apexAt && exit > low);
    assert(fabsf(entry - vIn) < vIn * .07f && fabsf(low - vMin) < vMin * .05f &&
           fabsf(exit - vExit) < vExit * .09f);
    if (track == RouteCount + 2)
        assert(from < -3 && to > 5);
    if (track == RouteCount + 1)
        assert(from > 1.9f && to < -5);
}

enum class Run { Attack, LateBrake, MissApex, Lift, Cautious };
struct Result {
    int place;
    float time, wide, rival;
};
Result competition(Game &g, int skill, Run run) {
    g.mode = 1;
    g.car = RS;
    g.track = RouteCount + 2;
    g.level = skill;
    g.ghosting = 1;
    g.start();
    g.countdown = 0;
    float wide = 0;
    const auto &r = g.route();
    for (int n = 0; n < 120 * 170 && g.screen == Drive; ++n) {
        // All attack runs use the same driver. Only change the pedals or
        // the target line at the first chicane. No physics overrides.
        bool chicane = g.progress > 550 && g.progress < 675;
        pilot(g, run == Run::Cautious ? .97f : 1.34f, .34f,
              chicane && run == Run::LateBrake ? -.42f : .033f,
              chicane && run == Run::MissApex ? .35f : 1.f, run != Run::Cautious);
        if (chicane && run == Run::Lift)
            g.in.gas = 0;
        if (g.progress > 550 && g.progress < 785) {
            float x = simd_dot(g.pos - r.at(g.progress), side(r.forward(g.progress)));
            wide = max(wide, fabsf(x - r.lateral(g.progress)));
        }
        g.tick(dt);
    }
    assert(g.screen == Results);
    for (int i = 0; i < 500 && !g.fieldDone; ++i)
        g.tick(dt);
    assert(g.fieldDone);
    float rival = 1e6f;
    for (auto &b : g.bots)
        rival = min(rival, b.timing.total);
    const char *names[] = {"attack", "late brake", "miss apex", "lift", "cautious"};
    printf("Monza %s %s %.3fs P%d, fastest rival %.3fs, chicane error %.2fm\n",
           levels[skill], names[int(run)], g.elapsed, g.place, rival, wide);
    return {g.place, g.elapsed, wide, rival};
}

int main() {
    Game g;
    g.rewindOff = 1;
    g.quality = 0;
    modesMatch(g);
    referenceStops(g);
    corner(g, Miata, RouteCount + 2, 2450, 2585, 93, 47, 65);
    corner(g, P1, RouteCount, 2360, 2480, 266, 252, 271);
    corner(g, P1, RouteCount + 1, 3520, 3690, 254, 192, 223);
    auto clean = competition(g, 8, Run::Attack);
    assert(clean.place == 1 && clean.wide < 1.f && clean.rival - clean.time < .35f);
    for (Run error : {Run::LateBrake, Run::MissApex, Run::Lift}) {
        auto lap = competition(g, 8, error);
        assert(lap.place > 1 && lap.time > clean.time);
        assert(fabsf(lap.rival - clean.rival) < dt);
        if (error != Run::Lift)
            assert(lap.wide > clean.wide + 3);
    }
    auto safe = competition(g, 8, Run::Cautious);
    auto average = competition(g, 3, Run::Cautious);
    assert(safe.place > 1 && average.place == 1 && fabsf(safe.time - average.time) < dt);
}
