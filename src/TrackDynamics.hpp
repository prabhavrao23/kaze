#pragma once
// All three driving modes share these limits. The two reference runs
// constrain opposite ends of the range. See RACING.md for the measurements.
// All accelerations are net m/s² on level asphalt. Aero terms are the added
// acceleration at 75 m/s, with a gradual cap above the reference speed.
struct TrackTune {
    float tyre, aero, brake, brakeAero;
    float sprint; // fraction of the high power acceleration curve
};
constexpr TrackTune trackTunes[] = {
    {14.8, 10.1, 14.7, 7.3, .20},  // GT3 RS
    {10.1, .6, 10.0, 1.1, 0},      // MX-5
    {14.3, 7.8, 14.0, 6.1, .33},   // Huracan
    {10.8, 1.0, 10.6, 1.5, 0},     // GR86
    {11.9, 2.6, 11.8, 2.7, .04},   // Supra
    {11.5, 2.2, 11.5, 2.3, .04},   // Mustang
    {13.5, 5.8, 13.5, 4.5, .21},   // M4 CSL
    {13.8, 5.3, 13.3, 4.4, .25},   // GT-R
    {13.7, 6.1, 13.5, 4.8, .24},   // C8
    {14.1, 6.7, 13.9, 5.8, .32},   // R8
    {14.8, 9.0, 14.3, 7.0, .55},   // F8
    {15.2, 11.1, 14.7, 8.5, .66},  // 720S
    {16.4, 18.5, 15.5, 10.8, 1},   // P1
    {16.1, 16.8, 15.2, 10.2, .96}, // LaFerrari
    {13.8, 8.6, 13.5, 7.5, 0},     // Chiron
    {11.6, 2.2, 11.4, 2.4, .02},   // E92
    {12.1, 2.9, 12.1, 2.9, .08},   // F82
};
static_assert(size(trackTunes) == CarCount);

struct TrackCar {
    TrackTune tune{};
    float peak = 0, vmax = 0;
    static TrackCar from(const Spec &c) { return {trackTunes[c.id], c.accel, c.vmax}; }

    static float air(float v) {
        float q = v * v / (75 * 75);
        return min(q, 1.36f + .15f * (q - 1.36f));
    }
    float grip(float v) const { return tune.tyre + tune.aero * air(v); }
    float stopping(float v) const { return tune.brake + tune.brakeAero * air(v); }
    float yawLimit(float v) const { return min(.218f * v, grip(v) / max(1.f, v)); }
    float power(float v) const {
        float u = sat(v / vmax);
        float road = driveForce(peak, vmax, v);
        // Shorter, lower-powered cars lose launch torque well before 100 km/h.
        road *= 1 - .32f * (1 - smooth((peak - 6.6f) / 3.5f)) * smooth((u - .15f) / .22f) *
                        (1 - smooth((u - .5f) / .2f));
        // Strong initial pull, falling through the gears to a long final drive.
        constexpr float speeds[] = {0, .22, .4, .51, .60, .67, .74, .82, .89, .95, 1};
        constexpr float thrust[] = {1, .97, .73, .525, .39, .31, .249, .165, .085, .054, .035};
        int j = 1;
        while (u > speeds[j])
            ++j;
        float race = peak * mixf(thrust[j - 1], thrust[j], (u - speeds[j - 1]) / (speeds[j] - speeds[j - 1]));
        return mixf(road, race, tune.sprint);
    }
    // Combined tyre use. Braking has priority. Unwinding brake pressure
    // frees lateral grip. On exit, unwind steering to put the power down.
    static float remaining(float load) { return sqrtf(max(0.f, 1 - load * load)); }
    static float brakeTurn(float pedal) { return remaining(.895f * pedal); }
    static float brakeRoom(float lateral) { return min(1.f, remaining(lateral) / .895f); }
    float powerRoom(float v, float lateral) const { return grip(v) * remaining(lateral); }
    float cornerSpeed(float k, float surface) const {
        // Solve v² k <= surface * grip(v). Repeat with the capped aero slope.
        auto bound = [&](float base, float slope) {
            return sqrtf(base / max(.00001f, k / surface - slope / (75 * 75)));
        };
        return min({vmax, bound(tune.tyre, tune.aero),
                    bound(tune.tyre + 1.36f * .85f * tune.aero, .15f * tune.aero)});
    }
};
