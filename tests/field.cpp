#include "../src/Drive.hpp"
#include <cassert>
#include <string_view>

// All 11 cars race each other. Leave the player's eighth slot empty so a
// human, Auto-Steering or ghost timing can't change the pace measurement.
int main(int argc, char **argv) {
    bool full = argc > 1 && string_view(argv[1]) == "--full";
    int hz = full ? 120 : 60;
    Game g;
    g.mode = 1;
    int starts = 0, corrections = 0, passes = 0, overlaps = 0, stalled = 0, regressions = 0;
    int topPasses = 0, topFixes = 0;
    vector<float> spreads;
    for (int c = 0; c < CarCount; ++c)
        for (int t = 0; t < trackCount; ++t) {
            array<int, rivals> previous;
            previous.fill(1500 * hz + 1);
            for (int level = full ? 0 : difficultyCount - 1; level < difficultyCount; ++level) {
                g.car = c;
                g.track = t;
                g.level = level;
                g.start();
                starts++;
                const auto &r = g.route();
                array<int, rivals> times{};
                int done = 0;
                for (int k = 1; k < 1500 * hz && done < rivals; ++k) {
                    g.grid.run(g.bots, r, 0, r.at(0), 0, 1.f / hz, g.finish(), false);
                    for (int i = 0; i < rivals; i++) {
                        auto &b = g.bots[i];
                        if (b.d >= g.finish()) {
                            if (!times[i]) {
                                done++;
                                times[i] = k;
                            }
                            continue;
                        }
                        assert(b.speed <= cars[b.type].vmax + .001f && b.speed >= 0);
                        assert(fabsf(b.lane) + cars[b.type].width < r.w);
                        if (b.speed < 4 && k > hz * 5)
                            stalled++;
                        for (int j = 0; j < i; j++) {
                            auto &a = g.bots[j];
                            if (a.d >= g.finish())
                                continue;
                            if (fabsf(b.d - a.d) < 4.55f && fabsf(b.lane - a.lane) < 1.94f)
                                overlaps++;
                        }
                    }
                }
                assert(done == rivals);
                sort(times.begin(), times.end());
                for (int index : {0, rivals / 2, rivals - 1})
                    if (times[index] >= previous[index]) {
                        regressions++;
                        fprintf(stderr, "Pace regression %s %s %s rank %d %.3f vs %.3f\n", cars[c].model,
                                r.name, levels[level], index + 1, float(times[index]) / hz,
                                float(previous[index]) / hz);
                    }
                previous = times;
                if (full) {
                    printf("%d %d %d %d %d", c, t, level, g.grid.corrections, g.grid.passes);
                    for (int k : times)
                        printf(" %.3f", float(k) / hz);
                    puts("");
                    fflush(stdout);
                }
                if (level == difficultyCount - 1) {
                    topFixes += g.grid.corrections;
                    topPasses += g.grid.passes;
                    spreads.push_back(100.f * (times.back() - times.front()) / times.front());
                }
                corrections += g.grid.corrections;
                passes += g.grid.passes;
            }
        }
    sort(spreads.begin(), spreads.end());
    printf("Unbeatable %d passes, %d corrections, median first to last gap %.2f%%, max %.2f%%\n", topPasses,
           topFixes, spreads[spreads.size() / 2], spreads.back());
    printf("%d Hz, %d starts, %d completed passes, %d separation corrections, %d overlap frames, %d stall "
           "frames, %d pace regressions\n",
           hz, starts, passes, corrections, overlaps, stalled, regressions);
    assert(!regressions && !overlaps && !stalled && passes > 0);
}
