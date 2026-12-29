#pragma once
// Closed-loop test driver. Supply only normal stick and pedal inputs to
// Game::tick. Invert the Standard stick response, then aim for a point
// on the line using the curvature of a circle tangent to the car.
float stickForTurn(float want, float v) {
    float x = 0, y = 1;
    for (int i = 0; i < 10; i++) {
        float t = .5f * (x + y);
        float gain = .78f - .59f * smooth((v - 26) / 52);
        if (t * (.96f + .04f * t + gain * t * (1 - t)) < fabsf(want))
            x = t;
        else
            y = t;
    }
    return copysignf(.5f * (x + y), want);
}
void pilot(Game &g, float reserve = 1.f, float look = .34f, float anticipation = .05f, float line = 1.f,
           bool fullExit = false) {
    auto &r = g.route();
    auto &plan = g.grid.guide;
    auto car = TrackCar::from(g.spec());
    float d = g.progress, v = g.speed, ahead = max(6.f, v * look);
    P aim = r.at(d + ahead) + side(r.forward(d + ahead)) * r.lateral(d + ahead) * line;
    float k = 2 * sinf(wrap(heading(aim - g.pos) - g.yaw + g.slip)) / max(2.f, simd_distance(aim, g.pos));
    float s = plan.surface;
    float target = plan.target(r, d + anticipation * v) * reserve;
    float dv = (target - v) * 24;
    float brake = sat(-dv / (s * car.stopping(v)));
    float turn = k * v / max(.001f, g.steeringRate(v) * s);
    float traction = car.grip(v) * s * TrackCar::remaining(turn);
    float a = fullExit ? dv : min(dv, traction);
    float drag = 1.12f + .021f * v * v / car.vmax;
    g.in.brake = brake;
    g.in.gas = brake ? 0 : sat((a + drag) / (car.power(v) + drag));
    g.in.turn = stickForTurn(turn / (1 - .14f * brake), v);
}
