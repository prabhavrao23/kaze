#pragma once
#include <deque>
#include <tuple>
#include <numeric>
#include <cstdarg>
#include <simd/simd.h>
#include <vector>
#include <array>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <cstdio>
using namespace std;
using V = simd_float3;
using P = simd_float2;
using M = simd_float4x4;
constexpr float kPi = M_PI;
float sat(float x) {
    return clamp(x, 0.f, 1.f);
}
float smooth(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
float mixf(float a, float b, float t) {
    return a + (b - a) * t;
}
float wrap(float a) {
    return remainderf(a, 2 * kPi);
}
float approach(float a, float b, float amount) {
    return a + clamp(b - a, -amount, amount);
}
P dir(float angle) {
    return {sinf(angle), cosf(angle)};
}
P side(P v) {
    return {v.y, -v.x};
}
float heading(P v) {
    return atan2f(v.x, v.y);
}
V v3(P p, float h = 0) {
    return {p.x, h, p.y};
}
V up = {0, 1, 0};
P xz(V v) {
    return {v.x, v.z};
}
template <typename T> T unit(T v) {
    return v / max(0.000001f, simd_length(v));
}
enum Region { Freeway, Highlands, City, Coast, Outback, Downs, RouteCount };
#include "Circuits.hpp"
constexpr float worldRadius = 3650;
float coastLine(float z) {
    return 1910 + 146 * sinf(.0031f * z) + 80 * cosf(.0052f * z) + 34 * sinf(.008f * z);
}
float coastLevel(float z) {
    return 7.2f + 34 * smooth(.58f + .50f * cosf(z * .003f + .65f)) + 3.7f * cosf(z * .0047f);
}
float shoreDistance(P p) {
    return coastLine(p.y) - p.x;
}
float terrain(P p) {
    if (p.x < -4400)
        return venueHeight(p);
    float x = p.x, z = p.y;
    float country = 32.f + 5.9f * sinf(x * .006f + .45f) * cosf(z * .005f) + 4 * sinf(.009f * z + .003f * x) +
                    5.8f * sinf(z * .002);
    float highland = smooth((-x - 240) / 1250) * smooth((z + 700) / 1020);
    float hills = 108 + 19 * sinf(.005f * x) * cosf(.0051f * z) + 11 * cosf(z * .006f);
    float town = smooth((750 - fabsf(x)) / 245) * smooth((-z - 660) / 215) * smooth((z + 2220) / 240);
    float dirt = smooth((-x - 1790) / 720);
    float height = mixf(country + highland * hills, 27, town);
    height = mixf(height, 47 + 6 * sinf(.004f * x) * cosf(.007f * z), dirt);
    if (x < 800)
        return height;
    float inside = shoreDistance(p);
    float bluff = coastLevel(z);
    float grade = mixf(bluff, height, smooth((inside - 56) / 490.f));
    grade += smooth((inside - 32) / 90) * smooth((510 - inside) / 250) * 24 * (.66 + .34 * sinf(z * .009f));
    // A rock shelf gives way to a long sloping beach and a shallow tidal zone.
    float beach = 1.1f + (inside + 46) * .079f;
    return mixf(grade, beach, smooth((-inside - 15) / 25));
}
V ground(P p, float height = 0) {
    return v3(p, terrain(p) + height);
}
#include "Garage.hpp"
#include "TrackDynamics.hpp"
struct Road {
    vector<P> pts, tan;
    vector<pair<P, P>> bounds;
    vector<float> limit, curve, line, raceCurve, raceArc;
    P lo{}, hi{};
    int corners = 0;
    float lateral(float d) const {
        float t = d / step;
        int i = floorf(t);
        return mixf(line[ix(i)], line[ix(i + 1)], t - i);
    }
    float w, step, length;
    float laneCenter(bool outer = false) const {
        if (w > 11.f)
            return w * (outer ? .712f : .287f);
        if (w > 9.5f)
            return w * (outer ? .696f : .237f);
        return (w - .55f) * .5f;
    }
    const char *name;
    int count() const { return (int)pts.size(); }
    int ix(int i) const { return (i % count() + count()) % count(); }
    P at(float d) const {
        float x = d / step;
        int i = floorf(x);
        return pts[ix(i)] + (pts[ix(i + 1)] - pts[ix(i)]) * (x - i);
    }
    P forward(float d) const { return unit(at(d + 3) - at(d - 3)); }
    float speed(float d) const { return limit[ix(floorf(d / step))]; }
    Road(const char *n, float width, vector<P> c, int venue = -1)
        : w(width * (venue < 0 ? 1.22f : 1.18f)), name(n) {
        vector<P> dense;
        vector<float> distances;
        length = 0;
        int k = c.size();
        for (int j = 0; j < k; j++) {
            P a = c[(j + k - 1) % k], b = c[j], e = c[(j + 1) % k], f = c[(j + 2) % k];
            int samples = venue < 0 ? 400 : max(5, int(simd_distance(b, e) * 2));
            // Cap spline handles on unevenly spaced map samples to avoid overshoot at chicanes.
            P span = e - b;
            float meters = simd_length(span);
            P start = unit(unit(b - a) + unit(span)) * min(meters, 2 * simd_length(b - a));
            P end = unit(unit(span) + unit(f - e)) * min(meters, 2 * simd_length(f - e));
            for (int l = 0; l < samples; l++) {
                float t = float(l) / samples;
                P p =
                    b + .5f * t * ((e - a) + t * ((2 * a - 5 * b + 4 * e - f) + t * (3 * b - 3 * e + f - a)));
                if (venue >= 0)
                    p = b + span * smooth(t) + start * (t * (1 - t) * (1 - t)) - end * (t * t * (1 - t));
                if (!dense.empty())
                    length += simd_distance(p, dense.back());
                distances.push_back(length);
                dense.push_back(p);
            }
        }
        length += simd_distance(dense.front(), dense.back());
        dense.push_back(dense.front());
        distances.push_back(length);
        int m = roundf(length / (venue < 0 ? 4.f : 2.5f));
        step = length / m;
        for (int i = 0, j = 0; i < m; i++) {
            while (distances[j + 1] < i * step)
                j++;
            pts.push_back(dense[j] + (dense[j + 1] - dense[j]) *
                                         ((i * step - distances[j]) / (distances[j + 1] - distances[j])));
        }
        if (venue >= 0) {
            // Smooth surveying noise, then normalise lap distance to the published length.
            for (int n = 0; n < 4; n++) {
                vector<P> next = pts;
                for (int i = 0; i < m; i++)
                    next[i] = (pts[ix(i - 2)] + pts[ix(i - 1)] * 2 + pts[i] * 3 + pts[ix(i + 1)] * 2 +
                               pts[ix(i + 2)]) /
                              9.f;
                pts.swap(next);
            }
            vector<float> cum{0};
            for (int i = 0; i < m; i++)
                cum.push_back(cum.back() + simd_distance(pts[i], pts[ix(i + 1)]));
            vector<P> path = pts;
            length = circuits[venue].length;
            step = length / m;
            for (int i = 0, j = 0; i < m; i++) {
                float d = cum.back() * i / m;
                while (j < m - 1 && cum[j + 1] < d)
                    j++;
                pts[i] = venueCenter(venue) +
                         (path[j] + (path[ix(j + 1)] - path[j]) * ((d - cum[j]) / (cum[j + 1] - cum[j]))) *
                             (length / cum.back());
            }
        }
        lo = hi = pts.front();
        for (auto p : pts) {
            lo = simd_min(lo, p);
            hi = simd_max(hi, p);
        }
        for (int begin = 0; begin < m; begin += 32) {
            P lo = pts[begin], hi = lo;
            for (int j = begin + 1; j < min(begin + 32, m); j++) {
                lo = simd_min(lo, pts[j]);
                hi = simd_max(hi, pts[j]);
            }
            bounds.push_back({lo, hi});
        }
        for (int i = 0; i < m; i++)
            tan.push_back(unit(pts[ix(i + 1)] - pts[ix(i - 1)]));
        for (int i = 0; i < m; i++) {
            float k = wrap(heading(tan[ix(i + 3)]) - heading(tan[ix(i - 3)])) / (step * 6);
            curve.push_back(k);
            float a = sat((fabsf(k) - .002f) / .02f);
            limit.push_back(clamp(sqrtf((17.3f - 3.7f * a) / max(.0001f, fabsf(k))), 9.f, 134.f));
        }

        // Reduce bending energy across the whole closed lap. Start at the
        // scale of a corner complex, then fine tune at the kerbs. Each
        // coordinate may only move on its own cross-section of the track.
        float room = min(6.25f, w - 1.58f);
        line.resize(m);
        vector<float> next(m);
        auto offsetPoint = [&](int j, int i) {
            j = ix(j);
            return (pts[j] - pts[i]) + side(tan[j]) * line[j];
        };
        for (float reach : {48.f, 30.f, 19.f, 12.f, 7.f, 4.f, 2.f}) {
            int h = max(1, int(roundf(reach / step)));
            for (int iter = 0; iter < 22; iter++) {
                for (int i = 0; i < m; i++) {
                    P q = (offsetPoint(i - h, i) + offsetPoint(i + h, i)) * (2.f / 3) -
                          (offsetPoint(i - 2 * h, i) + offsetPoint(i + 2 * h, i)) * (1.f / 6);
                    next[i] = clamp(mixf(line[i], simd_dot(q, side(tan[i])), .34f), -room, room);
                }
                line.swap(next);
            }
        }
        // Smooth the lateral slope and measure the curvature and length
        // of the resulting path, including the lap seam.
        for (int k = 0; k < 3; k++) {
            for (int i = 0; i < m; i++)
                next[i] = (line[ix(i - 1)] + 2 * line[i] + line[ix(i + 1)]) * .25f;
            line.swap(next);
        }
        int h = max(2, int(roundf(9 / step)));
        for (int i = 0; i < m; i++) {
            if (fabsf(curve[i]) > .005f && fabsf(curve[ix(i - 1)]) <= .005f)
                corners++;
            P center = offsetPoint(i, i);
            P a = center - offsetPoint(i - h, i), b = offsetPoint(i + h, i) - center;
            float span = max(step, (simd_length(a) + simd_length(b)) * .5f);
            raceCurve.push_back(wrap(heading(b) - heading(a)) / span);
            raceArc.push_back(clamp(span / (step * h), .65f, 1.38f));
        }
        for (int j = 2 * m - 1; j >= 0; j--) {
            float next = limit[ix(j + 1)];
            limit[ix(j)] = min(limit[ix(j)], sqrtf(next * next + 2 * 14.5f * step));
        }
    }
};
struct Hit {
    float dist = 1e6, d = 0;
    int r = 0;
    P pos = {};
};
struct Tunnel {
    int road;
    float start, end;
    int accent;
    bool contains(int id, float d) const { return road == id && d >= start && d < end; }
};
// Clear of junctions, bridges and the coast cliff. Distances follow each loop.
constexpr Tunnel tunnels[] = {{Freeway, 435, 774, 0x42939a},   {Freeway, 3720, 4260, 0xc97439},
                              {Highlands, 280, 635, 0x248493}, {Highlands, 4720, 5070, 0xc77937},
                              {Coast, 3110, 3530, 0x4ab4c3},   {Coast, 7210, 7560, 0x468c9a},
                              {Downs, 4050, 4330, 0xbc7138}};
struct World {
    vector<Road> roads;
    struct Obstacle {
        P pos;
        float r;
    };
    vector<Obstacle> obstacles;
    vector<char> rails[trackCount];
    World() {
        roads.emplace_back("South Freeway", 11,
                           vector<P>{P{0, -1250}, P{0, -420}, P{0, 420}, P{40, 1290}, P{397, 1780},
                                     P{966, 1900}, P{1300, 1540}, P{1150, 820}, P{835, 468}, P{945, 65},
                                     P{815, -330}, P{1000, -740}, P{875, -1410}, P{462, -2040}, P{16, -2040},
                                     P{0, -1730}});
        roads.emplace_back("Gumtree Pass", 5.3,
                           vector<P>{P{-385, 200}, P{-690, 444}, P{-836, 830}, P{-620, 1060}, P{-812, 1230},
                                     P{-1080, 1030}, P{-1165, 1190}, P{-972, 1485}, P{-1250, 1720},
                                     P{-1550, 1450}, P{-1590, 885}, P{-1320, 462}, P{-1460, 40},
                                     P{-1080, -307}, P{-663, -210}, P{-316, -480}, P{175, -233}, P{175, 115},
                                     P{-85, 60}});
        roads.emplace_back("Bay City", 8.2,
                           vector<P>{P{-595, -1590}, P{-595, -1330}, P{-595, -1070}, P{-545, -930},
                                     P{-388, -930}, P{-144, -930}, P{201, -930}, P{416, -941}, P{472, -1035},
                                     P{472, -1270}, P{416, -1370}, P{230, -1370}, P{140, -1466},
                                     P{140, -1710}, P{49, -1829}, P{-215, -1836}, P{-480, -1836},
                                     P{-585, -1770}});
        vector<P> coast;
        auto coastline = [&](int z) { coast.push_back(P{coastLine(z) - 3, float(z)}); };
        for (int z = 0; z <= 2415; z += 105)
            coastline(z);
        for (P p : vector<P>{P{2022, 2540}, P{1750, 2730}, P{1350, 2640}, P{1100, 2260}, P{575, 1840},
                             P{428, 1420}, P{814, 911}, P{1360, 515}, P{1220, -30}, P{1375, -590},
                             P{1210, -1250}, P{940, -1720}, P{1110, -2240}, P{1475, -2545}, P{1720, -2402}})
            coast.push_back(p);
        for (int z = -2205; z < 0; z += 105)
            coastline(z);
        roads.emplace_back("Surf Coast", 5.88f, coast);
        roads.emplace_back("Red Dust", 6.57f,
                           vector<P>{P{-2880, -685}, P{-3150, -110}, P{-2870, 410}, P{-3035, 925},
                                     P{-2806, 1500}, P{-2280, 1540}, P{-2180, 1057}, P{-1690, 710},
                                     P{-1360, 920}, P{-1230, 550}, P{-1550, 295}, P{-1720, -240},
                                     P{-1500, -580}, P{-1890, -1050}, P{-2270, -827}, P{-2515, -1100}});
        roads.emplace_back("Sunset Downs", 5.15f,
                           vector<P>{P{-1060, -2820}, P{-1728, -2920}, P{-2320, -2644}, P{-2510, -2060},
                                     P{-2360, -1335}, P{-1980, -795}, P{-1350, -1040}, P{-920, -1590},
                                     P{-660, -2130}, P{124, -2397}, P{727, -2090}, P{1280, -1910},
                                     P{1570, -2520}, P{1160, -3040}, P{572, -3115}, P{50, -2790},
                                     P{-507, -3062}});
        for (int j = 0; j < venueCount; j++) {
            const auto &t = circuits[j];
            roads.emplace_back(t.name, t.width, vector<P>(t.points, t.points + t.count), j);
        }
    }
    Hit nearPoint(P p, int only = -1, int ignore = -1) const {
        Hit h;
        for (int r = 0; r < roads.size(); r++) {
            if (r == ignore || (only >= 0 && r != only))
                continue;
            if (only < 0 && (p.x < -4400) != (r >= RouteCount))
                continue;
            const Road &a = roads[r];
            if (simd_distance_squared(p, simd_min(a.hi, simd_max(a.lo, p))) > h.dist * h.dist)
                continue;
            float best = h.dist * h.dist + 30;
            int index = -1;
            for (int j = 0; j < a.bounds.size(); j++) {
                auto [lo, hi] = a.bounds[j];
                P nearest = simd_max(lo, simd_min(p, hi));
                if (simd_distance_squared(p, nearest) >= best)
                    continue;
                for (int i = j * 32; i < min(j * 32 + 32, a.count()); i++) {
                    float d = simd_distance_squared(a.pts[i], p);
                    if (d < best) {
                        best = d;
                        index = i;
                    }
                }
            }
            if (index == -1)
                continue;
            for (int i = index - 1; i <= index; i++) {
                P x = a.pts[a.ix(i)], v = a.pts[a.ix(i + 1)] - x;
                float t = sat(simd_dot(p - x, v) / simd_dot(v, v));
                P q = x + v * t;
                float d = simd_distance(q, p);
                if (d < h.dist)
                    h = {d, a.step * (a.ix(i) + t), r, q};
            }
        }
        return h;
    }
};
const char *biome[RouteCount] = {"FOUR LANES",   "FOREST BENDS", "CITY BLOCKS",
                                 "OCEAN CLIFFS", "GRAVEL",       "FARMLAND"};
const char *trafficNames[] = {"Off", "Light", "Normal", "Heavy"};
const char *modes[] = {"Free drive", "Circuit race", "Time trial"};
enum Screen { Garage, Drive, Pause, Results, Map, Help, Difficulty };
enum Action {
    Confirm,
    Back,
    Left,
    Right,
    Prev,
    Next,
    Camera,
    Reset,
    ShiftUp,
    ShiftDown,
    ToggleMap,
    Settings,
    Units,
    PowerMode,
    Telemetry,
    Mute,
    Configure, Timing
};
struct Input {
    float gas = 0, brake = 0, turn = 0;
    P right = {};
    bool rewind = false;
    bool hand = false, clutch = false, look = false;
};
struct LapLog {
    array<float, 3> splits{};
    float total = 0;
    int done = 0;
    void cross(float at) {
        if (done < splits.size() && at > total) {
            splits[done++] = at - total;
            total = at;
        }
    }
    float fastest() const {
        return done ? *min_element(splits.begin(), splits.begin() + done) : 0;
    }
};
struct AutoCar {
    P pos;
    float yaw, speed, d, lane;
    int road, type;
    bool passed = false, phased = false;
    float damage = 0, cruise = 0;
    P dent = {};
    int passing = -1;
    float passSide = 0;
    float lateralSpeed = 0, commit = 0, wait = 0, line = 0, steer = 0, brake = 0;
    float shove = 0, contactDelay = 0;
    int ratio = 1;
    float gearCut = 0;
    LapLog timing;
};
#include "Race.hpp"
string fmt(const char *form, ...) {
    char buf[200];
    va_list args;
    va_start(args, form);
    vsnprintf(buf, sizeof buf, form, args);
    va_end(args);
    return buf;
}
string clockTime(float t) {
    int ms = roundf(t * 1000);
    return fmt("%02d:%02d.%03d", ms / 60000, (ms / 1000) % 60, ms % 1000);
}
struct Game {
    World w;
    float showroom = 0;
    bool inspecting = false;
    bool boosted = true;
    float glance = 0;
    bool rearView() const { return in.look || glance > 0; }
    Screen screen = Garage, returnTo = Garage;
    int destination = Coast;
    int car = 0, mode = 0, track = Coast, level = 4, traffic = 2, row = 0, gear = 1, gate = 1, place = 1,
        score = 0;
    bool cockpit = false, muted = false, showFPS = false, pad = false, vsync = true;
    Grid grid;
    int laps = 1, quality = 2;
    float missTimer = 0, brakeDemand = 0, offTimer = 0, lapStart = 0, personalLap = 0;
    bool metric = true;
    bool manual[CarCount] = {false, true, false};
    float time = 0, elapsed = 0, countdown = 0, steer = 0, speed = 0, yaw = 0, camYaw = 0, slip = 0,
          rpm = 950, shift = 0, roll = 0, pitch = 0, progress = 0, impact = 0, noticeTime = 0, chain = 0,
          navDir = 1;
    float best[CarCount][trackCount] = {};
    float alternateBest[CarCount][trackCount] = {};
    bool newBest = false, showTiming = false;
    LapLog myTimes;
    double finishClock = 0;
    bool fieldDone = false;
    void (*saveLap)(int, int, bool, float) = nullptr;
    P pos = {};
    Hit hit;
    string notice;
    Input in;
    vector<AutoCar> bots;
    vector<P> trail;
    float trailTime = 0, wheelRotation = 0, overrideTime = 0, reverseDelay = 0;
    struct Tread {
        P p, s;
        float h;
    };
    vector<Tread> skids;
#include "Drift.hpp"
#include "Assists.hpp"
    float units() const { return metric ? 3.6f : 1.f / .44704f; }
    float distanceUnit() const { return metric ? 1000.f : 1609.344f; }
    string distanceLabel(float metres, bool precise = false) const {
        return fmt(metric ? (precise ? "%.3f KM" : "%.1f km") : (precise ? "%.2f MI" : "%.1f mi"),
                   metres / distanceUnit());
    }
    const char *unitName() const { return metric ? "KM/H" : "MPH"; }
    const Spec &spec() const {
        if (!boosted)
            return stick() ? stockCars[car] : stockAutomaticCars[car];
        return stick() ? cars[car] : automaticCars[car];
    }
    const Road &route() const { return w.roads[track]; }
    bool stick() const { return manual[car]; }
    bool circuit() const { return track >= RouteCount; }
    int lapCount() const { return mode == 1 ? laps : 1; }
    // One timing plane per visible flag pair. Spread them evenly so that
    // the last pair isn't almost on top of the finish line.
    int lapGates() const { return max(1, int(roundf(route().length / (circuit() ? 183.f : 210.f)))); }
    int gates() const { return lapGates() * lapCount(); }
    int lap() const { return min(lapCount(), 1 + (gate - 1) / lapGates()); }
    float finish() const { return route().length * lapCount(); }
    static constexpr const char *drivers[gridSize] = {
        "M. Hart", "K. Tan", "A. Silva", "J. Bell", "L. Rossi", "N. Park",
        "D. Walsh", "V. Singh", "R. Fox", "T. Ito", "S. Reed", "YOU"};
    const LapLog &times(int id) const { return id == rivals ? myTimes : bots[id].timing; }
    array<int, gridSize> standings() const {
        array<int, gridSize> order;
        iota(order.begin(), order.end(), 0);
        auto distance = [&](int i) { return i == rivals ? progress : bots[i].d; };
        sort(order.begin(), order.end(), [&](int a, int b) {
            bool doneA = times(a).done == laps, doneB = times(b).done == laps;
            if (doneA != doneB) return doneA;
            if (doneA && times(a).total != times(b).total) return times(a).total < times(b).total;
            if (!doneA && distance(a) != distance(b)) return distance(a) > distance(b);
            return a < b;
        });
        return order;
    }
    void advanceField(float dt, double now, bool interact) {
        float before[rivals];
        for (int i = 0; i < rivals; i++) before[i] = bots[i].d;
        grid.run(bots, route(), progress, pos, interact ? speed : 0, dt, finish(), interact, nonContact());
        fieldDone = true;
        for (int i = 0; i < rivals; i++) {
            auto &b = bots[i];
            auto &log = b.timing;
            float lineAt = route().length * (log.done + 1);
            if (log.done < laps && before[i] < lineAt && b.d >= lineAt)
                log.cross(now - dt * (b.d - lineAt) / (b.d - before[i]));
            if (b.d < finish()) fieldDone = false;
        }
    }
    float spacing() const { return route().length / lapGates(); }
    float gateDist() const { return spacing() * gate; }
    int nextMarker() const { return gate; }
    float flagOffset() const { return route().w + .92f; }
    bool throughGate(P before, P after) const {
        P center = route().at(gateDist()), f = route().forward(gateDist()), s = side(f);
        float a = simd_dot(before - center, f), b = simd_dot(after - center, f);
        if (a > 0 || b < 0 || b <= a || speed <= 0 || simd_dot(dir(yaw - slip), f) <= 0)
            return false;
        P hit = before + (after - before) * (-a / (b - a));
        // At the instant the center crosses, the car must straddle a pole
        // or pass between them. A diagonal crossing cuts a wider section.
        P nose = dir(yaw);
        float half = min(spec().width / max(.001f, fabsf(simd_dot(nose, f))),
                         spec().length / max(.001f, fabsf(simd_dot(nose, s))));
        return fabsf(simd_dot(hit - center, s)) <= flagOffset() + half;
    }
    static constexpr int syncRow = 6;
    int volume = 100;
    int volumeRow() const { return mode == 1 ? 9 : 8; }
    int rowCount() const { return volumeRow() + 1; }
    void setVolume(int value) {
        volume = clamp(value, 0, 100);
        muted = false;
    }
    bool drivingCircuit() const { return mode && circuit() && screen != Garage; }
    float scale() const { return quality == 0 ? .68f : quality == 1 ? .85f : 1.f; }
    float lift(int road) const { return road >= RouteCount ? .018f : .035f * road; }
    float tunnelBlend() const {
        if (hit.r >= RouteCount || hit.dist > w.roads[hit.r].w + .55f)
            return 0;
        for (auto bore : tunnels)
            if (bore.contains(hit.r, hit.d))
                return smooth(min(hit.d - bore.start, bore.end - hit.d) / 12);
        return 0;
    }
    void say(string str, float t = 1.6) {
        notice = std::move(str);
        noticeTime = t;
    }
    void spawn(float d, float lane) {
        pos = route().at(d) + side(route().forward(d)) * lane;
        yaw = camYaw = heading(route().forward(d));
        gear = 1;
        smoke.clear();
        tires = {};
        stopTime = 0;
        navDir = 1;
        overrideTime = reverseDelay = 0;
        steer = slip = speed = roll = pitch = shift = 0;
        rpm = 950;
        hit = w.nearPoint(pos);
    }
    void locate(AutoCar &b) {
        auto &r = w.roads[b.road];
        P f = r.forward(b.d);
        b.pos = r.at(b.d) + side(f) * b.lane;
        b.yaw = heading(f) + ((b.speed < 0 || b.cruise < 0) ? kPi : 0) + b.steer;
    }
    void start() {
        dent = {};
        history.clear();
        rewinding = false;
        recordTime = wear = damage = orbit = elevation = glance = 0;
        pan = {};
        screen = Drive;
        skids.clear();
        bots.clear();
        trail.clear();
        noticeTime = chain = impact = elapsed = progress = 0;
        gate = 1;
        newBest = fieldDone = false;
        myTimes = {};
        finishClock = 0;
        score = 0;
        if (!mode && circuit())
            track = Coast;
        place = mode == 1 ? 8 : 1;
        countdown = mode ? 3.2f : 0;
        missTimer = brakeDemand = offTimer = lapStart = personalLap = 0;
        spawn(0, mode == 1 ? -2.08f : -route().laneCenter());
        if (mode) {
            grid.setup(bots, route(), track, car, level, boosted);
            if (mode == 1)
                for (auto &b : bots)
                    locate(b);
            else
                bots.clear();
        }
        if (!mode) {
            grid.prepareRoads(w, spec());
            populateTraffic();
        }
    }
    const RacePlan &drivingLine() const { return mode ? grid.guide : grid.lanes[hit.r][navDir > 0]; }
    void populateTraffic() {
        if (mode)
            return;
        bots.clear();
        if (!traffic)
            return;
        // Maintain lane spacing around each loop. Each direction has its own
        // pace, so slow vehicles can't stack up in the passing lane.
        constexpr float spacing[] = {0, 680, 312, 156};
        for (int j = 0; j < RouteCount; j++) {
            auto &road = w.roads[j];
            int lanes = (j == Freeway || j == City) ? 4 : 2;
            int count = max(1, int(roundf(road.length / (spacing[traffic] * (j == Outback ? 2.8f : 1.f)))));
            for (int lane = 0; lane < lanes; lane++) {
                float direction = lane % 2 ? -1 : 1;
                float speed = j == City ? (lane < 2 ? 12.2f : 9.4f) + (lane % 2) * .83f
                                        : (lane < 2 ? (j ? 16 : 26) : 18) + (lane % 2 ? 1.7f : 0);
                float offset = (lane == 0 ? .82f : lane == 1 ? .54f : lane == 2 ? .32f : .09f);
                for (int i = 0; i < count; i++) {
                    float d = road.length / count * (i + offset) + elapsed * direction * speed;
                    AutoCar b = {{},
                                 0,
                                 speed * direction,
                                 d,
                                 -road.laneCenter(lane >= 2) * direction,
                                 j,
                                 3 + (i * 7 + lane * 3 + j) % 6};
                    b.cruise = b.speed;
                    locate(b);
                    if (simd_distance(pos, b.pos) > 42)
                        bots.push_back(b);
                }
            }
        }
    }
    void changeTraffic(int delta) {
        traffic = (traffic + delta + 4) % 4;
        if (screen == Pause)
            populateTraffic();
    }
    int pauseRows() const { return mode == 2 ? 8 : 9; }
    int pauseSyncRow() const { return pauseRows() - 4; }
    void recover() {
        if (countdown > 0)
            return;
        if (mode) {
            progress = gateDist() - spacing();
            spawn(progress, 0);
            elapsed += 2;
            if (mode == 1) {
                for (int i = 0; i < 120; i++)
                    advanceField(1.f / 60, elapsed - 2 + (i + 1) / 60., false);
                for (auto &b : bots)
                    locate(b);
            }
            missTimer = offTimer = 0;
            say("RECOVERED   +2 SEC");
        } else {
            track = hit.r;
            spawn(hit.d, -route().laneCenter());
            say("BACK ON ROAD");
        }
    }
    void act(Action a) {
        if (a == Timing) {
            if (mode == 1 && screen == Drive) showTiming = !showTiming;
            return;
        }
        if (a == PowerMode) {
            if (screen == Garage && !inspecting) {
                boosted = !boosted;
                swap(best, alternateBest);
            }
            return;
        }
        if (a == Units) {
            metric = !metric;
            return;
        }
        if (a == Telemetry) {
            showFPS = !showFPS;
            return;
        }
        if (a == Mute) {
            muted = !muted;
            return;
        }
        if (screen == Garage && (a == Camera || inspecting)) {
            if (a == Camera || a == Confirm || a == Back) {
                inspecting = !inspecting;
                if (!inspecting)
                    showroom = 0;
            } else if (a == Left || a == Right) {
                car = (car + (a == Left ? -1 : 1) + CarCount) % CarCount;
                preset = 0;
            } else if (a == Prev || a == Next) {
                showroom = a == Prev ? 1.55f : 0.f;
            }
            return;
        }
        if (screen == Difficulty) {
            if (a == Prev || a == Next)
                setting = (setting + (a == Next ? 1 : settingCount - 1)) % settingCount;
            if (a == Left || a == Right)
                adjust(a == Right ? 1 : -1);
            if (a == Back || a == Confirm || a == Configure)
                screen = returnTo;
            return;
        }
        if (a == Configure && (screen == Garage || screen == Pause)) {
            returnTo = screen;
            screen = Difficulty;
            return;
        }
        if (screen == Map && mode == 0) {
            if (a == Prev || a == Left)
                destination = (destination + RouteCount - 1) % RouteCount;
            if (a == Next || a == Right)
                destination = (destination + 1) % RouteCount;
            if (a == Confirm) {
                track = destination;
                start();
                say(route().name);
                return;
            }
        }
        if (screen == Map || screen == Help) {
            if (a == Back || a == Confirm || a == ToggleMap || a == Settings)
                screen = returnTo;
            return;
        }
        if (a == Settings) {
            returnTo = screen;
            screen = Help;
            return;
        }
        if (screen == Drive) {
            if (a == Back) {
                screen = Pause;
                row = 0;
            }
            if (a == ToggleMap) {
                returnTo = Drive;
                destination = mode ? track : hit.r;
                pan = {};
                screen = Map;
            }
            if (a == Camera)
                cockpit = !cockpit;
            if (a == Reset && !rewinding)
                recover();
            if (a == ShiftUp || a == ShiftDown) {
                if (rewinding)
                    return;
                if (clutchRequired() && !in.clutch) {
                    say("HOLD CLUTCH TO SHIFT", 1);
                    return;
                }
                int g = clamp(gear + (a == ShiftUp ? 1 : -1), 1, spec().gears);
                if (speed > spec().tops[g - 1] * 1.005f) {
                    say("RPM TOO HIGH");
                    return;
                }
                if (g != gear) {
                    gear = g;
                    shift = stick() ? .095f : .068f;
                    overrideTime = stick() ? 0 : 3.6f;
                    noticeTime = 0;
                }
            }
            return;
        }
        if (screen == Results) {
            if (a == Confirm)
                start();
            if (a == Back) {
                screen = Garage;
                row = 0;
            }
            return;
        }
        if (screen == Pause) {
            if (a == Back) {
                screen = Drive;
                return;
            }
            if (a == Prev || a == Next)
                row = (row + (a == Next ? 1 : pauseRows() - 1)) % pauseRows();
            if (row == 3 && (a == Left || a == Right)) {
                setVolume(volume + (a == Left ? -5 : 5));
                return;
            }
            if (row == pauseSyncRow() && (a == Left || a == Right || a == Confirm)) {
                vsync = !vsync;
                return;
            }
            if (row == pauseRows() - 3 && (a == Left || a == Right || a == Confirm)) {
                act(Telemetry);
                return;
            }
            if (mode == 1 && row == 4 && (a == Left || a == Right || a == Confirm)) {
                showTiming = !showTiming;
                return;
            }
            if (!mode && row == 4 && (a == Left || a == Right || a == Confirm)) {
                changeTraffic(a == Left ? -1 : 1);
                return;
            }
            if (a == Confirm) {
                if (row == 0)
                    screen = Drive;
                if (row == 1)
                    start();
                if (row == 2) {
                    returnTo = Pause;
                    screen = Help;
                }
                if (row == 3)
                    muted = !muted;
                if (row == pauseRows() - 2)
                    act(Configure);
                if (row == pauseRows() - 1) {
                    screen = Garage;
                    row = 0;
                }
            }
            return;
        }
        if (a == Confirm) {
            start();
            return;
        }
        int rows = rowCount();
        if (a == Prev || a == Next) {
            do
                row = (row + (a == Next ? 1 : rows - 1)) % rows;
            while ((row == 3 && mode == 2));
        }
        if (a == Right || a == Left) {
            int k = a == Right ? 1 : -1;
            if (row == 0) {
                car = (car + k + CarCount) % CarCount;
                preset = 0;
            }
            if (row == 1) {
                if (!mode) {
                    destination = track;
                    track = ringTrack;
                }
                mode = (mode + k + 3) % 3;
                if (!mode)
                    track = destination < RouteCount ? destination : Coast;
            }
            if (row == 2) {
                int n = mode ? trackCount : RouteCount;
                track = (track + k + n) % n;
            }
            if (row == 3 && mode == 1)
                level = (level + k + difficultyCount) % difficultyCount;
            if (row == 3 && mode == 0)
                changeTraffic(k);
            if (row == 4) {
                shiftMode((gearbox() + k + 3) % 3);
                preset = 0;
            }
            if (row == 5)
                quality = (quality + k + 4) % 4;
            if (row == syncRow)
                vsync = !vsync;
            if (row == 7)
                metric = !metric;
            if (row == volumeRow())
                setVolume(volume + 5 * k);
            else if (row == 8)
                laps = (laps - 1 + k + 3) % 3 + 1;
        }
    }
#include "Contact.hpp"
    float steeringRate(float speed, bool off = false) const {
        // A bounded low-speed turning radius plus aerodynamic grip at speed.
        float grip = off ? 12.f : spec().grip + 9.5f * smooth((speed - 28.f) / 61.f);
        float response = steering == 2 && !off ? 1.04f + .14f * (1 - smooth((speed - 22) / 55)) : 1.f;
        return response * min(speed * .215f, grip / sqrtf(speed * speed + (steering == 2 ? 105.f : 175.f)));
    }
    void tick(float dt) {
        time += dt;
        if (screen == Garage)
            showroom = wrap(showroom + in.right.x * dt * 2.14f);
        if (screen == Map)
            pan = simd_clamp(pan + in.right * P{-1, 1} * dt * 530.f, P{-400, -300}, P{400, 300});
        if (screen == Drive) {
            // A short upward flick is a direct rear check even from cockpit.
            // Side input cancels the glance and starts a free orbit.
            bool flick = in.right.y > .66f && fabsf(in.right.x) < .36f;
            if (flick || in.look) {
                if (flick)
                    glance = max(.31f, glance);
                orbit = elevation = 0;
            } else if (fabsf(in.right.x) > .19f || in.right.y < -.3f)
                glance = 0;
            if (!flick)
                glance = max(0.f, glance - dt);
            if (!rearView() && fabsf(in.right.x) > .001f)
                orbit = wrap(orbit - in.right.x * dt * 3.95f);
            else if (simd_length(in.right) < .01f)
                orbit = approach(orbit, 0, dt * 5);
            elevation = approach(elevation, rearView() ? 0.f : in.right.y * 2.1f, dt * 6);
            if (replay(dt))
                return;
        }
        // Keep simulating the remaining drivers without delaying Retry or Garage.
        if (screen == Results && mode == 1 && !fieldDone) {
            for (int i = 0; i < 180 && !fieldDone; ++i) {
                finishClock += 1. / 120;
                advanceField(1.f / 120, finishClock, false);
                if (finishClock > elapsed + 7200) fieldDone = true;
            }
        }
        if (screen != Drive)
            return;
        noticeTime = max(0.f, noticeTime - dt);
        impact = max(0.f, impact - dt);
        shift = max(0.f, shift - dt);
        if (countdown > 0) {
            countdown -= dt;
            rpm = approach(rpm, 950 + in.gas * (launchOff ? 5600 : 3400), dt * 8500);
            if (countdown <= 0)
                say("GO", .8);
            return;
        }
        elapsed += dt;
        auto &c = spec();
        float v0 = fabsf(speed);
        bool off = hit.dist > w.roads[hit.r].w + .7f;
        Input original = in;
        const Road &guideRoad = mode ? route() : w.roads[hit.r];
        float roadD = mode ? progress : hit.d, sign = mode ? 1 : navDir;
        if (speed >= 0 && (steering < 2 || braking == 0)) {
            float preview = roadD + sign * max(5.f, v0 * .49f);
            P target = guideRoad.at(preview);
            if (mode)
                target += side(guideRoad.forward(preview)) * guideRoad.lateral(preview) * .82f;
            else
                target -= side(guideRoad.forward(preview)) * sign * guideRoad.laneCenter();
            float aim = wrap(heading(target - pos) - yaw);
            float assist = clamp(aim / max(.08f, steeringRate(v0) * .32f), -1.f, 1.f);
            if (steering < 2)
                in.turn = mixf(in.turn, assist, steering == 0 ? 1.f : .48f);
            float safe = mode ? grid.guide.target(guideRoad, roadD) : guideRoad.speed(roadD);
            if (braking == 0 && speed > 5)
                in.brake = max(in.brake, sat((speed - safe * .83f + 1) * .55f));
        }
        overrideTime = max(0.f, overrideTime - dt);
        if (!stick() && ((speed < 2 && in.brake > .1f) || speed > c.tops[gear - 1] * .997f))
            overrideTime = 0;
        if (!stick() && !overrideTime && shift <= 0) {
            if (gear < c.gears && speed > c.tops[gear - 1] * .97f) {
                gear++;
                shift = .078f;
            }
            if (gear > 1 && speed < c.tops[gear - 2] * .78f) {
                gear--;
                shift = .068f;
            }
        }
        float top = c.tops[gear - 1];
        // The clutch authorizes a manual shift in act(). Holding it on its own
        // keeps the selected ratio engaged. Only an accepted shift cuts torque.
        float gas = shift > 0 ? 0 : in.gas * (1 - sat(in.brake * 1.25f));
        float ratio = max(0.f, speed) / top;
        // Strong pull in the upper gears, then a progressive approach to the limiter.
        float fast = sat(v0 / c.vmax);
        float roadLoad = .34f + (.021f * c.vmax) * fast * fast;
        float thrust = (driveForce(c.accel, c.vmax, v0) + roadLoad) * gas;
        if (gear < c.gears)
            thrust *= 1 - .96f * smooth((ratio - .982f) / .022f);
        if ((stick() || overrideTime > 0) && gear > 1)
            thrust *= max(.13f, sat(ratio * 1.9f));
        if (mode == 1)
            thrust *= 1.f + .14f * grid.tow;
        float drag = roadLoad + (1 - gas) * .78f;
        bool burning = in.gas > .7f && original.hand && original.brake < .1f && v0 < .7f && stopTime <= 0 && shift <= 0;
        tires.burn = approach(tires.burn, burning ? 1.f : 0.f, dt * (burning ? 3.8f : 7.f));
        float spin = sat(gas * 1.4f - .57f) * sat((23 - v0) / 16) * sat((c.accel - 6) / 7);
        if (!launchOff && gear == 1)
            spin = 0;
        if (traction == 0)
            spin *= .28f;
        float accel = thrust * (1 - .46f * spin) * (damageMode == 2 ? 1 - .43f * damage : 1) - drag;
        // Assisted brakes take priority even while a throttle key is still held.
        float brake = in.brake * (1.23f - .23f * in.brake);
        brakeDemand = brake;
        float lockup = braking == 2 ? sat((brake - .84f) * 7) * sat(v0 / 10) : 0;
        if (speed > 0)
            accel -= (1 - .24f * lockup) * brake * (car == 1 ? 20.5f : 25.f);
        bool gravel = hit.r == Outback && !off;
        if (off)
            accel -= .65f + speed * .035f;
        else if (gravel)
            accel -= .48f + speed * .036f;
        if (shoreDistance(pos) < -26)
            accel -= 4 + speed * .11f;
        if (in.hand)
            accel -= 7;
        // Holding the brake from speed pauses at rest. A fresh press from
        // stationary engages reverse directly, with no clutch needed for backing up.
        if (in.brake < .075f || in.gas > .1f)
            reverseDelay = 0;
        if (speed > 0) {
            speed = clamp(speed + accel * dt, 0.f, min(c.vmax, top * 1.012f));
            if (speed == 0 && in.brake > .1f)
                reverseDelay = .44f;
        } else if (reverseDelay > 0) {
            reverseDelay = max(0.f, reverseDelay - dt);
        } else if (in.brake > .15f && in.gas < .1f && !in.hand) {
            speed = max(-12.f, speed - 7 * dt * in.brake);
        } else if (speed < 0) {
            speed = min(0.f, speed + (gas * 19 + 3 + in.hand * 11) * dt);
        } else if (in.brake < .1f && !in.hand) {
            speed = max(0.f, accel * dt);
        }
        if (burning) {
            speed = 0;
            reverseDelay = .38f;
        }
        if (stopTime > 0) {
            stopTime = max(0.f, stopTime - dt);
            speed = gas = 0;
            brakeDemand = 1;
        }
        float targetRPM = max(950.f, fabsf(speed) / top * c.redline + gas * max(0.f, 1800 - speed * 260));
        rpm = approach(rpm, targetRPM, dt * (shift > 0 ? 24000 : 14000));
        // Short, predictable steering ramps. Reverse direction faster than
        // initial turn-in and keep lateral slip out of ordinary lane changes.
        float v = fabsf(speed);
        float raw = in.turn * (.84f + .16f * fabsf(in.turn));
        if (steering == 2) {
            float t = fabsf(in.turn);
            float gain = .78f - .59f * smooth((v - 26.f) / 52.f);
            raw = clamp(in.turn * (.96f + .04f * t + gain * t * (1 - t)), -1.f, 1.f);
        }
        float response = (steer * raw < 0             ? 14.f
                          : fabsf(raw) < fabsf(steer) ? 12.f
                                                      : mixf(9.85f, 6.6f, sat(v / 65)));
        if (steering == 2)
            response *= 1.37f;
        steer = approach(steer, raw, dt * response);
        float brakeGrip = steering == 2 ? 1.f - .07f * brake - .15f * brake * brake
                                        : 1 + .13f * brake - .29f * brake * brake;
        float rate = steeringRate(v, off) * (brakeGrip - .028f * gas * fabsf(steer)) * (gravel ? .85f : 1.f);
        if (damageMode == 2)
            wear = sat(wear + dt * v * (1 + 3 * fabsf(slip) + lockup * 4) / 115000);
        rate *= (1 - .72f * lockup) * (damageMode == 2 ? 1 - .34f * wear : 1) * (steering == 3 ? 1.11f : 1);
        rotateCar(dt, v, rate, spin, off, gravel);
        P old = pos;
        pos += dir(yaw - slip) * speed * dt;
        wheelRotation = wrap(wheelRotation - speed * dt / .34f);

        obstacles(old);
        P rear = pos - dir(yaw) * c.axle;
        emitSmoke(dt, rear, off, gravel);
        if (!off && (tires.burn > .15f || (v > 6 && (in.hand || fabsf(slip) > .19f || in.brake > .94f))) &&
            (skids.empty() || simd_distance(rear, skids.back().p) > .44f)) {
            if (tires.burn > .15f)
                skids.push_back({rear - dir(yaw) * .36f, side(dir(yaw)), .10f + lift(hit.r)});
            skids.push_back({rear, side(dir(yaw)), .097f + lift(hit.r)});
            if (skids.size() > 490)
                skids.erase(skids.begin());
        }
        camYaw += wrap(yaw - slip * .83f - camYaw) * (1 - expf(-dt * 9.8f));
        roll = mixf(roll, -steer * sat(v / 12) * .039f, dt * 10);
        pitch = mixf(pitch, clamp(accel * .0024f, -.04f, .024f) * sat(v), dt * 7);
        updateBots(dt, old);
        hit = w.nearPoint(pos);
        if ((!circuit() &&
             (fabsf(pos.x) > worldRadius || fabsf(pos.y) > worldRadius || shoreDistance(pos) < -52.f)) ||
            (circuit() && hit.dist > 42))
            recover();
        if (mode) {
            auto &r = route();
            Hit q = hit.r == track ? hit : w.nearPoint(pos, track);
            float d = q.d + r.length * roundf((gateDist() - q.d) / r.length);
            float edge = q.dist - r.w;
            offTimer = edge > 1.1f ? offTimer + dt : 0;
            if (circuit() && offTimer > 1.25f) {
                speed = approach(speed, 0, dt * 1.5f);
                say("TRACK LIMITS", .18f);
            }
            if (circuit() && edge > 5.3f) {
                // Glide along the barrier on a glancing contact. Measure
                // only the velocity into the wall, not the speed along it.
                P tangent = r.forward(d),
                  normal = side(tangent) * copysignf(1, simd_dot(pos - q.pos, side(tangent)));
                barrierContact(-normal, edge - 5.18f);
                hit = w.nearPoint(pos);
                edge = 5.18f;
            }
            if (throughGate(old, pos)) {
                missTimer = 0;
                if (gate % lapGates() == 0) {
                    myTimes.cross(elapsed);
                    float run = elapsed - lapStart;
                    if (run > 0 && (!best[car][track] || run < best[car][track])) {
                        newBest = true;
                        best[car][track] = run;
                        if (saveLap) saveLap(car, track, boosted, run);
                    }
                    if (!personalLap || run < personalLap)
                        personalLap = run;
                    lapStart = elapsed;
                    if (gate < gates())
                        say(fmt("LAP %d    %s", lap(), clockTime(run).c_str()));
                }
                if (gate == gates()) {
                    place = 1;
                    for (auto &b : bots)
                        if (b.d >= finish())
                            place++;
                    progress = finish();
                    in = original;
                    screen = Results;
                    finishClock = elapsed;
                    return;
                }
                gate++;
            }
            progress = clamp(d, gateDist() - spacing(), gateDist());
            if (d > gateDist() + 3) {
                missTimer += dt;
                if (missTimer > 1.35f)
                    recover();
                else
                    say(rewindOff ? "ROUTE MISSED   /   RECOVERING" : "ROUTE MISSED   /   REWIND OR RECOVER",
                        .16f);
            } else {
                missTimer = 0;
                if (d < gateDist() - spacing() - 25)
                    say("WRONG WAY", .18f);
            }
        } else {
            navDir = simd_dot(dir(yaw), w.roads[hit.r].forward(hit.d)) < 0 ? -1 : 1;
            chain -= dt;
            if (impact <= 0 && (fabsf(speed) > 42 || fabsf(slip) > .25f)) {
                score += v > 42 ? 1 : 2;
                chain = 3;
            }
            if (chain <= 0)
                score = 0;
            trailTime -= dt;
            if (trailTime <= 0) {
                trailTime = .5;
                trail.push_back(pos);
                if (trail.size() > 450)
                    trail.erase(trail.begin());
            }
        }

        in = original;
    }
};
