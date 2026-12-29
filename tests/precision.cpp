#include "../src/Drive.hpp"
#include <cassert>

// Remove battles and staggered starts to measure each driver's flying lap.
// Run the regular planner, throttle, braking, shifts and steering at 120 Hz.
int main() {
    Game g;
    // Sorted Stock flying-lap times (120 Hz ticks) from the Build 9 archive.
    // Every seat should now beat its previous benchmark with a tight spread.
    constexpr int reference[][rivals] = {
        {15651, 15709, 15767, 15804, 15825, 15862, 15922, 15959, 15980, 16017, 16079},
        {19266, 19335, 19406, 19452, 19476, 19521, 19594, 19641, 19664, 19711, 19787},
        {16118, 16182, 16248, 16289, 16313, 16354, 16423, 16465, 16488, 16532, 16602},
        {12170, 12213, 12255, 12283, 12297, 12324, 12368, 12395, 12410, 12437, 12483},
        {15065, 15122, 15181, 15218, 15239, 15277, 15339, 15377, 15398, 15436, 15500},
        {12839, 12888, 12937, 12969, 12987, 13018, 13072, 13105, 13122, 13155, 13210},
        {11231, 11268, 11305, 11328, 11341, 11365, 11403, 11427, 11440, 11464, 11504},
        {14138, 14194, 14250, 14286, 14306, 14342, 14401, 14437, 14457, 14494, 14557},
        {12087, 12133, 12179, 12209, 12226, 12256, 12306, 12337, 12354, 12385, 12440},
    };
    int row = 0;
    g.boosted = false;
    g.mode = 1;
    g.level = difficultyCount - 1;
    g.laps = 2;
    for (int c : {Miata, RS, P1})
        for (int t : {RouteCount + 2, RouteCount + 1, ringTrack - 1}) {
            g.car = c;
            g.track = t;
            g.start();
            // Fix all seats to the same model to isolate difficulty from matchmaking.
            for (int i = 0; i < rivals; ++i) {
                g.bots[i].type = c;
                auto &spec = stockAutomaticCars[c];
                g.grid.plans[i].make(g.route(), spec, spec, g.level, i, false);
            }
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
            assert(spread < .5f);
            for (int rank = 0; rank < rivals; ++rank)
                assert(ticks[rank] < reference[row][rank]);
            ++row;
        }
}
