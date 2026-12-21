// Included by Game. Travel direction is yaw - slip. During a power slide,
// steering changes the travel arc independently of the chassis heading.
struct WheelState {
    float slide = 0, hold = 0, spin = 0, angle = 0, burn = 0, smokeTime = 0;
} tires;
struct Puff {
    simd_float4 origin;
    simd_float4 motion;
};
vector<Puff> smoke;
void rotateCar(float dt, float v, float rate, float spin, bool off, bool gravel) {
    float sign = copysignf(1, speed);
    float turn = rate * steer * sign;
    float speedRange = smooth((speed - 4) / 8) * (1 - .65f * smooth((speed - 34) / 31));
    bool initiate = in.hand && fabsf(steer) > .22f;
    bool breakTraction = traction && in.gas > .83f && fabsf(steer) > .68f && v < 37 && spec().accel > 8;
    if ((initiate || breakTraction) && speedRange > .17f) {
        tires.slide = copysignf(1, steer);
        tires.hold = initiate ? .85f : .58f;
    }
    float counter = sat(-steer * tires.slide);
    bool balance = in.gas > .35f && counter > .085f && counter < .87f;
    if (balance && tires.hold > 0 && v > 8 && in.brake < .15f)
        tires.hold = max(.41f, tires.hold);
    tires.hold = max(0.f, tires.hold - dt * (in.brake > .32f ? 3.5f : in.gas < .22f ? 2.2f : 1.f));
    if (speed < 4)
        tires.hold = 0;
    float carry = smooth(tires.hold / .37f) * speedRange;
    float before = slip;
    float drift = smooth((v - 5) / 11) * (off ? .054f : gravel ? .102f : 0) * steer;
    drift += steer * (spin * .31f + (stability ? .17f : 0) * sat(v / 37) * fabsf(steer) +
                      (steering == 3 ? .076f : 0) * sat(v / 28));
    if (carry > 0) {
        float angle = .28f + .24f * in.gas + .12f * in.hand + .105f * stability + .08f * traction;
        drift = mixf(drift, tires.slide * angle * (1 - .61f * counter * counter), carry);
        // Throttle carries the turn. Countersteer opens the radius to
        // unwind it without instantly reversing the direction of travel.
        turn = mixf(turn, rate * (tires.slide * (.52f + .23f * in.gas) + .63f * steer), carry);
        speed = approach(speed, 0, dt * carry * (2.6f + fabsf(slip) * 4.8f));
    }
    if (stability && fabsf(drift) > .09f)
        turn += drift * .73f;
    // A slide can rotate the chassis faster than the direction of travel.
    // Countersteering or disabling stability cannot beat the tyre limit.
    turn = clamp(turn, -rate, rate);
    slip = mixf(slip, drift, 1 - expf(-dt * (carry > 0 ? 4.6f : 6.5f)));
    yaw += turn * dt + slip - before;
    float wheelSlip = tires.burn > .1f ? tires.burn : max(spin, carry * in.gas * .87f);
    tires.spin = approach(tires.spin, wheelSlip, dt * 5.6f);
    tires.angle = wrap(tires.angle - dt * tires.spin * 98.f);
    if (tires.spin > .01f) {
        float flare = spec().redline * min(.992f, .29f + .72f * tires.spin + .026f * sinf(elapsed * 69));
        rpm = approach(rpm, max(flare, rpm), dt * 25700);
        if (damageMode == 2)
            wear = sat(wear + tires.spin * dt * .004f);
    }
}
void emitSmoke(float dt, P rear, bool off, bool gravel) {
    for (auto &p : smoke)
        p.origin.w += dt;
    erase_if(smoke, [](auto &p) { return p.origin.w > 1.55f; });
    tires.smokeTime -= dt;
    float dust = (off || gravel) ? sat((speed - 9) / 23) : 0;
    float density = max({sat((fabsf(slip) - .10f) * 2.65f), tires.spin, dust * .74f});
    if (density < .08f || tires.smokeTime > 0 || quality == 0 || stopTime > 0)
        return;
    tires.smokeTime = quality == 3 ? .028f : quality == 2 ? .043f : .068f;
    for (float s : {-1.f, 1.f}) {
        P p = rear + side(dir(yaw)) * s * (spec().width - .12f);
        float noise = sinf(elapsed * 213.f + s * 2.83f);
        P wind =
            dir(yaw - slip) * max(0.f, speed * .12f - 1.34f) + side(dir(yaw)) * s * (1.32f + noise * .7f);
        smoke.push_back(
            {{p.x, terrain(p) + .28f, p.y, 0}, {wind.x, wind.y, density * (dust > 0 ? -1 : 1), noise}});
    }
}
