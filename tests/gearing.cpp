#include "../src/Drive.hpp"
#include <cassert>
int main() {
    // Independent MAX targets from SPEEDS.md in km/h, including mph conversions.
    constexpr float expected[] = {296, 199.5587f, 329, 225.3082f, 275, 304, 308, 321, 312.213f,
                                  331, 340, 346.009f, 375, 402, 490.484f, 305, 305};
    static_assert(size(expected) == CarCount);
    Game g;
    g.track = Freeway;
    g.traffic = 0;
    for (bool boosted : {true, false})
        for (int car = 0; car < CarCount; car++)
            for (bool manual : {false, true}) {
                g.car = car;
                g.manual[car] = manual;
                g.boosted = boosted;
                g.start();
                auto &spec = g.spec();
                g.in = {};
                g.in.clutch = manual;
                g.in.gas = 1;
                float last = 0, marks[4] = {}, first = 0;
                int previous = 1;
                assert(fabsf(spec.vmax - (boosted ? kmh(expected[car]) : baseCars[car].vmax)) < .001f);
                for (int tick = 0; tick < 120 * 62; tick++) {
                    // A repeatable flat test section on the freeway, with no bends.
                    if (tick % 24 == 0) {
                        g.pos = g.route().at(50);
                        g.yaw = heading(g.route().forward(50));
                    }
                    if (manual && g.gear < spec.gears && g.speed > spec.tops[g.gear - 1] * .975f)
                        g.act(ShiftUp);
                    g.tick(1.f / 120);
                    if (previous != g.gear) {
                        assert(g.gear == previous + 1);
                        previous = g.gear;
                        if (g.gear == 2)
                            first = g.elapsed;
                        if (g.gear == spec.gears)
                            last = g.elapsed;
                    }
                    for (int k = 0; k < 4; k++)
                        if (g.speed >= kmh((k + 1) * 100) && !marks[k])
                            marks[k] = g.elapsed;
                    assert(g.speed <= spec.vmax + .0001f);
                    if (g.speed >= spec.vmax - .001f)
                        break;
                }
                printf("%s  %-12s %2d%s   1st %.2f  100 %.2f  200 %.2f  300 %.2f  400 %.2f   final %.2f to "
                       "%.2f = %.2fs   limit %.1f km/h\n",
                       boosted ? "max" : "stock", spec.model, spec.gears, manual ? "M" : "A", first,
                       marks[0], marks[1], marks[2], marks[3], last, g.elapsed, g.elapsed - last,
                       g.speed * 3.6);
                assert(first > 0 && last > first && g.gear == spec.gears && g.speed > spec.vmax - .005f);
                assert(g.elapsed - last > 11.f && g.elapsed - last < 25.f);
                assert(fabsf(g.rpm / spec.redline - 1) < .002f);
            }
}
