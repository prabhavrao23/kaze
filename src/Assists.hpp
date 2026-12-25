// Included in Game. Input aids are independent of opponent pace.
static constexpr int settingCount = 12;
int ghosting = 0;
bool nonContact() const {
    return mode == 1 && (ghosting == 1 || (ghosting == 2 && elapsed < 25));
}
int setting = 0, preset = 0, braking = 1, steering = 2, traction = 0, stability = 0, line = 0, damageMode = 0,
    rewindOff = 0, launchOff = 0;
bool plainManual[CarCount] = {};
float wear = 0, damage = 0, orbit = 0, elevation = 0;
P pan = {};
bool rewinding = false;
bool clutchRequired() const {
    return stick() && !plainManual[car];
}
int gearbox() const {
    return !stick() ? 0 : plainManual[car] ? 1 : 2;
}
void shiftMode(int value) {
    if (gearbox() == value)
        return;
    manual[car] = value != 0;
    plainManual[car] = value == 1;
    gear = clamp(gear, 1, spec().gears);
    while (gear < spec().gears && speed > spec().tops[gear - 1])
        gear++;
    overrideTime = shift = 0;
    history.clear();
}
static constexpr const char *labels[] = {"Drivatar Difficulty",
                                         "Driving Assists Preset",
                                         "Braking",
                                         "Steering",
                                         "Traction Control",
                                         "Stability Control",
                                         "Shifting",
                                         "Driving Line",
                                         "Damage & Tire Wear",
                                         "Rewind",
                                         "Launch Control",
                                         "Race Ghosting"};
static constexpr const char *choices[settingCount][7] = {
    {},
    {"Custom", "All Assists", "Assisted Steering and Braking", "Easy", "Medium", "Hard", "Ultimate"},
    {"Assisted", "Anti-Lock On", "Anti-Lock Off"},
    {"Auto-Steering", "Assisted", "Standard", "Simulation"},
    {"On", "Off"},
    {"On", "Off"},
    {"Automatic", "Manual", "Manual w/ Clutch"},
    {"Full", "Braking Only", "Off"},
    {"None", "Cosmetic", "Simulation"},
    {"On", "Off"},
    {"On", "Off"},
    {"Off", "On", "First 25 Seconds"}};
static constexpr int counts[] = {difficultyCount, 7, 3, 4, 2, 2, 3, 3, 3, 2, 2, 3};
int *field(int i) {
    int *fields[] = {&level,  &preset, &braking,    &steering,  &traction,  &stability,
                     nullptr, &line,   &damageMode, &rewindOff, &launchOff, &ghosting};
    static_assert(size(fields) == settingCount && size(labels) == settingCount &&
                  size(counts) == settingCount);
    return fields[i];
}
int value(int i) {
    auto x = field(i);
    return x ? *x : gearbox();
}
const char *choice(int i) {
    return i ? choices[i][value(i)] : levels[level];
}
void setValue(int i, int n) {
    n = clamp(n, 0, counts[i] - 1);
    if (auto x = field(i))
        *x = n;
    else
        shiftMode(n);
}
void adjust(int delta) {
    int i = setting;
    setValue(i, (value(i) + counts[i] + delta) % counts[i]);
    if (i == 1 && preset) {
        static constexpr int packs[][9] = {{0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 0, 0, 0, 0, 0, 0, 0},
                                           {1, 1, 0, 0, 0, 0, 0, 0, 0}, {1, 2, 0, 0, 0, 1, 1, 0, 0},
                                           {1, 2, 1, 1, 1, 1, 1, 0, 1}, {2, 3, 1, 1, 2, 2, 2, 1, 1}};
        for (int k = 2; k <= 10; k++)
            setValue(k, packs[preset - 1][k - 2]);
    }
    if (i >= 2 && i <= 10)
        preset = 0;
    if (rewindOff) {
        history.clear();
        rewinding = false;
        recordTime = 0;
    }
    if (i == 0 && returnTo == Pause && mode == 1) {
        for (int j = 0; j < rivals; j++)
            grid.plans[j].make(route(), (boosted ? automaticCars : stockAutomaticCars)[bots[j].type], spec(),
                               level, j, track == Outback);
    }
}
struct Moment {
    WheelState tires;
    P pos, dent;
    float stopTime, speed, yaw, camYaw, slip, rpm, steer, pitch, roll, elapsed, progress, lapStart,
        personalLap, damage, wear, offTimer, missTimer, brakeDemand, chain, wheelRotation, shift,
        overrideTime;
    int gate, gear, place, score, passes;
    vector<AutoCar> bots;
    LapLog times;
    bool record;
};
deque<Moment> history;
float recordTime = 0;
bool replay(float dt) {
    if (rewindOff || countdown > 0) {
        rewinding = false;
        return false;
    }
    if (in.rewind) {
        if (!rewinding)
            recordTime = 0;
        rewinding = true;
        recordTime -= dt * 2;
        if (recordTime <= 0 && !history.empty()) {
            recordTime += .05f;
            auto &a = history.back();
            tie(tires, pos, dent, stopTime, speed, yaw, camYaw, slip, rpm, steer, pitch, roll, elapsed,
                progress, lapStart, personalLap, damage, wear, offTimer, missTimer, brakeDemand, chain,
                wheelRotation, shift, overrideTime, gate, gear, place, score, grid.overtakes) =
                tie(a.tires, a.pos, a.dent, a.stopTime, a.speed, a.yaw, a.camYaw, a.slip, a.rpm, a.steer,
                    a.pitch, a.roll, a.elapsed, a.progress, a.lapStart, a.personalLap, a.damage, a.wear,
                    a.offTimer, a.missTimer, a.brakeDemand, a.chain, a.wheelRotation, a.shift, a.overrideTime,
                    a.gate, a.gear, a.place, a.score, a.passes);
            bots = std::move(a.bots);
            myTimes = a.times;
            newBest = a.record;
            fieldDone = false;
            history.pop_back();
            hit = w.nearPoint(pos);
            impact = reverseDelay = grid.passFlash = grid.tow = grid.sideLeft = grid.sideRight = 0;
            smoke.clear();
            skids.clear();
            trail.clear();
        }
        say(history.empty() ? "REWIND LIMIT" : "REWIND", .12);
        return true;
    }
    rewinding = false;
    recordTime -= dt;
    if (recordTime <= 0) {
        recordTime += .05f;
        if (history.size() >= 160)
            history.pop_front();
        history.push_back({tires,        pos,       dent,        stopTime,    speed,         yaw,
                           camYaw,       slip,      rpm,         steer,       pitch,         roll,
                           elapsed,      progress,  lapStart,    personalLap, damage,        wear,
                           offTimer,     missTimer, brakeDemand, chain,       wheelRotation, shift,
                           overrideTime, gate,      gear,        place,       score,         grid.overtakes,
                           bots, myTimes, newBest});
    }
    return false;
}
