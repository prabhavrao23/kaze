#include "../src/Drive.hpp"
#include <cassert>

// Remove battles and staggered starts to measure each driver's flying lap.
// Run the regular planner, throttle, braking, shifts and steering at 120 Hz.
int main() {
    Game g;
    g.mode = 1;
    g.level = difficultyCount - 1;
    g.laps = 2;
    for (int c : {Miata, RS, P1})
        for (int t : {RouteCount + 2, RouteCount + 1, ringTrack - 1}) {
            g.car = c;
            g.track = t;
            g.start();
            auto initial = g.bots;
            const auto &r = g.route();
            array<int, rivals> ticks{};
            for (int i = 0; i < rivals; i++) {
                g.bots = initial;
                for (auto &b : g.bots)
                    b.d = g.finish() + 100;
                auto &b = g.bots[i];
                b.d = b.wait = b.line = b.lane = 0;
                int lapStart = 0;
                for (int n = 1; n < 120 * 650; n++) {
                    g.grid.run(g.bots, r, 0, r.at(0), 0, 1.f / 120, g.finish(), false);
                    if (!lapStart && b.d >= r.length)
                        lapStart = n;
                    if (b.d >= g.finish()) {
                        ticks[i] = n - lapStart;
                        break;
                    }
                }
                assert(ticks[i] > 0);
            }
            sort(ticks.begin(), ticks.end());
            float spread = 100.f * (ticks.back() - ticks.front()) / ticks.front();
            printf("%s / %s / 11 flying laps %.3f to %.3f seconds, %.2f%% gap\n", cars[c].model, r.name,
                   ticks.front() / 120.f, ticks.back() / 120.f, spread);
            assert(spread < 2.f);
        }
}
