#pragma once

// Car top speeds refer to the stock trim listed in SPEEDS.md. Gear spacing,
// grip and launch force are arcade tuning. Physics uses m/s throughout.
enum Model {
    RS,
    Miata,
    Huracan,
    GR86,
    Supra,
    Mustang,
    M4,
    GTR,
    Stingray,
    R8,
    F8,
    M720,
    P1,
    LaFerrari,
    Chiron,
    E92,
    F82,
    CarCount
};
constexpr int gridSize = 12;
constexpr int rivals = gridSize - 1;
constexpr float mph(float n) {
    return n * .44704f;
}
constexpr float kmh(float n) {
    return n / 3.6f;
}
struct Spec {
    const char *make, *model, *engine;
    float vmax, accel, grip, redline;
    int gears, cylinders;
    float tops[10];
    int paint;
    float length, width, height, axle, radius;
    bool turbo;
    int id = 0;
};
constexpr Spec baseCars[] = {
    {"PORSCHE",
     "911 GT3 RS",
     "4.0 L   /   FLAT SIX",
     kmh(296),
     13.0,
     24.8,
     9000,
     7,
     6,
     {28, 43, 54, 64, 73, 83, 100},
     0x304a7d,
     2.286,
     .96,
     1.319,
     1.248,
     .358,
     false},
    {"MAZDA",
     "MX-5 Miata",
     "1999   /   1.8 L   /   INLINE FOUR",
     mph(123),
     6.2,
     21.3,
     7000,
     5,
     4,
     {27, 45, 63, 80, 100},
     0xbe2025,
     1.98,
     .837,
     1.214,
     1.133,
     .296,
     false},
    {"LAMBORGHINI",
     "Huracan EVO",
     "5.2 L   /   V10",
     kmh(325),
     14.2,
     23.9,
     8500,
     7,
     10,
     {28, 42, 54, 64, 73, 83, 100},
     0xfe9211,
     2.255,
     .988,
     1.17,
     1.327,
     .349,
     false},
    {"TOYOTA",
     "GR86",
     "2.4 L   /   FLAT FOUR",
     mph(140),
     7.55,
     22.7,
     7500,
     6,
     4,
     {26, 41, 55, 68, 82, 100},
     0xf2f1eb,
     2.133,
     .887,
     1.31,
     1.288,
     .315,
     false},
    {"TOYOTA",
     "GR Supra 3.0",
     "3.0 L   /   TURBO SIX",
     mph(155),
     10.2,
     22.9,
     7000,
     6,
     6,
     {27, 43, 57, 70, 83, 100},
     0xe5c10b,
     2.19,
     .927,
     1.292,
     1.235,
     .337,
     true},
    {"FORD",
     "Mustang GT",
     "5.0 L   /   V8",
     kmh(249),
     10.45,
     21.6,
     7400,
     6,
     8,
     {28, 44, 59, 71, 83, 100},
     0x2765bd,
     2.393,
     .956,
     1.378,
     1.36,
     .346,
     false},
    {"BMW",
     "M4 CSL",
     "3.0 L   /   TWIN TURBO SIX",
     kmh(307),
     12.05,
     23.85,
     7200,
     8,
     6,
     {21, 34, 46, 57, 66, 75, 85, 100},
     0x97a0aa,
     2.397,
     .95,
     1.387,
     1.426,
     .346,
     true},
    {"NISSAN",
     "GT-R R35",
     "3.8 L   /   TWIN TURBO V6",
     kmh(315),
     13.8,
     23.45,
     7100,
     6,
     6,
     {25, 41, 54, 66, 80, 100},
     0x695783,
     2.355,
     .948,
     1.37,
     1.39,
     .354,
     true},
    {"CHEVROLET",
     "Corvette C8",
     "6.2 L   /   V8",
     mph(194),
     13.45,
     23.8,
     6600,
     8,
     8,
     {23, 35, 47, 57, 66, 75, 85, 100},
     0xeb5b12,
     2.316,
     .97,
     1.235,
     1.361,
     .352,
     false},
    {"AUDI",
     "R8 V10",
     "5.2 L   /   V10 PERFORMANCE",
     kmh(331),
     13.7,
     24.05,
     8700,
     7,
     10,
     {26, 42, 54, 64, 73, 83, 100},
     0x38b6be,
     2.215,
     .970,
     1.24,
     1.325,
     .349,
     false},
    {"FERRARI",
     "F8 Tributo",
     "3.9 L   /   TWIN TURBO V8",
     kmh(340),
     14.4,
     24.1,
     8000,
     7,
     8,
     {25, 40, 52, 63, 73, 82, 100},
     0x991324,
     2.306,
     .99,
     1.206,
     1.355,
     .355,
     true},
    {"MCLAREN",
     "720S",
     "4.0 L   /   TWIN TURBO V8",
     kmh(341),
     14.85,
     24.5,
     8500,
     7,
     8,
     {26, 40, 53, 64, 73, 82, 100},
     0x31ac67,
     2.272,
     .965,
     1.196,
     1.335,
     .355,
     true},
    {"MCLAREN",
     "P1",
     "3.8 L   /   HYBRID V8",
     mph(217),
     15.25,
     25.6,
     8500,
     7,
     8,
     {26, 41, 53, 63, 72, 81, 100},
     0xf67712,
     2.294,
     .973,
     1.19,
     1.335,
     .358,
     true},
    {"FERRARI",
     "LaFerrari",
     "6.3 L   /   HYBRID V12",
     kmh(350),
     15.65,
     25.15,
     9250,
     7,
     12,
     {27, 42, 53, 64, 73, 82, 100},
     0xdc1022,
     2.351,
     .996,
     1.116,
     1.333,
     .355,
     false},
    {"BUGATTI",
     "Chiron",
     "8.0 L   /   QUAD TURBO W16",
     kmh(420),
     16.6,
     21.65,
     6700,
     7,
     16,
     {24, 37, 49, 60, 70, 81, 100},
     0x1659b7,
     2.272,
     1.019,
     1.212,
     1.355,
     .365,
     true},
    {"BMW",
     "M3 E92",
     "4.0 L   /   V8",
     kmh(250),
     9.45,
     22.75,
     8300,
     6,
     8,
     {26, 42, 57, 70, 83, 100},
     0xf2eee4,
     2.308,
     .902,
     1.418,
     1.381,
     .339,
     false},
    {"BMW",
     "M4 F82",
     "3.0 L   /   TWIN TURBO SIX",
     kmh(250),
     10.6,
     23.36,
     7600,
     6,
     6,
     {27, 43, 57, 70, 83, 100},
     0x298dbf,
     2.336,
     .935,
     1.383,
     1.406,
     .345,
     true},
};
static_assert(size(baseCars) == CarCount);
constexpr const char *levels[] = {"Tourist",        "New Racer", "Novice", "Average",   "Above Average",
                                  "Highly Skilled", "Expert",    "Pro",    "Unbeatable"};
constexpr int difficultyCount = size(levels);

// MAX is an individual top-speed target, not a percentage of showroom speed.
// Reference editions, measured runs and ungoverned estimates are in SPEEDS.md.
struct SpeedTarget { float speed; const char *basis; };
constexpr SpeedTarget maxTune[] = {
    {kmh(296), "992  /  FACTORY"},
    {mph(124), "10TH ANN.  /  ROAD TEST"},
    {kmh(329), "EVO  /  ESTIMATE"},
    {mph(140), "6MT  /  FACTORY"},
    {kmh(275), "A90 FINAL  /  FACTORY"},
    {kmh(304), "GT 6MT  /  ESTIMATE"},
    {kmh(308), "CSL  /  ESTIMATE"},
    {kmh(321), "NISMO  /  ESTIMATE"},
    {mph(194), "STINGRAY  /  FACTORY"},
    {kmh(331), "QUATTRO  /  FACTORY"},
    {kmh(340), "TRIBUTO  /  FACTORY"},
    {mph(215), "720S  /  RUNWAY TEST"},
    {kmh(375), "P1  /  ESTIMATE"},
    {kmh(402), "LAFERRARI  /  ESTIMATE"},
    {kmh(490.484f), "300+  /  PROTOTYPE RUN"},
    {kmh(305), "E92 GTS  /  FACTORY"},
    {kmh(305), "F82 GTS  /  FACTORY"},
};
static_assert(size(maxTune) == CarCount);
static_assert([] {
    for (int id = 0; id < CarCount; ++id)
        if (maxTune[id].speed < baseCars[id].vmax) return false;
    return true;
}());

// The base table stores the relative speed at redline in each gear as
// a percentage of the final drive. Convert once, so all consumers use m/s.
// The optional gearboxes match the alternate gear counts in SPEEDS.md.
constexpr auto makeGarage(bool automatic, bool boosted) {
    array<Spec, CarCount> a{};
    copy_n(baseCars, CarCount, a.begin());
    auto fit = [&](int id, initializer_list<float> v) {
        a[id].gears = int(v.size());
        copy(v.begin(), v.end(), a[id].tops);
    };
    if (automatic) {
        fit(Miata, {33, 55, 78, 100});
        fit(Supra, {23, 35, 47, 57, 66, 75, 85, 100});
        fit(Mustang, {23, 32, 39, 47, 55, 63, 71, 79, 87, 100});
        fit(E92, {25, 40, 52, 63, 73, 83, 100});
        fit(F82, {26, 41, 53, 64, 74, 84, 100});
    }
    for (auto &c : a) {
        c.id = int(&c - a.data());
        if (boosted) {
            c.vmax = maxTune[c.id].speed;
            c.accel *= 1.06f;
        }
        for (int j = 0; j < c.gears; j++)
            c.tops[j] = c.vmax * (c.tops[j] / 100.f);
    }
    return a;
}
constexpr auto cars = makeGarage(false, true), automaticCars = makeGarage(true, true);
constexpr auto stockCars = makeGarage(false, false), stockAutomaticCars = makeGarage(true, false);
constexpr float gridSpacing = 4.25f;

// Base road-car acceleration in m/s². TrackCar::power blends this curve
// with the higher-output tune for AI opponents. Players use this curve directly.
inline float driveForce(float peak, float limit, float speed) {
    float u = sat(speed / limit);
    float launch = min(peak, 9.4f + .098f * peak);
    if (u <= .28f)
        return launch * (1.f - .05f * smooth(u / .28f));
    if (u <= .45f)
        return mixf(launch * .95f, launch * .63f, (u - .28f) / .17f);
    float pull = min(launch * .48f, limit * .037f);
    if (u <= .59f)
        return mixf(launch * .63f, pull, (u - .45f) / .14f);
    // The last fifth of the speed range takes about 16 seconds. Top gear
    // stays usable all the way to the limiter, including with a manual box.
    if (u < .80f)
        return mixf(pull, limit * .0185f, (u - .59f) / .21f);
    return limit * mixf(.0185f, .006f, (u - .80f) / .20f);
}

// Share the road coupes with the garage. The remaining three silhouettes are
// a short-wheelbase 4WD, a compact hatch and a touring wagon.
constexpr int commuterModels[6] = {E92, -1, GR86, -1, F82, -1};
struct TrafficSpec {
    float half, width, roof, belt, axle, tire, rake, hood;
};
constexpr TrafficSpec trafficShapes[] = {{2.144, .927, 1.816, 1.105, 1.322, .381, .235, 1.06},
                                         {2.036, .858, 1.461, .927, 1.268, .318, .484, 1.16},
                                         {2.367, .924, 1.565, .982, 1.405, .349, .392, 1.23}};

P trafficSize(int id) {
    int i = clamp(id - 3, 0, 5);
    if (commuterModels[i] >= 0) {
        const auto &spec = cars[commuterModels[i]];
        return {spec.length, spec.width};
    }
    auto &spec = trafficShapes[i / 2];
    return {spec.half + (i == 1 ? .115f : 0.f), spec.width};
}
