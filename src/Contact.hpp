// Contacts share a consistent inside/outside normal. Arcade steering is
// retained, but only speed along the impact normal can cause major damage.
float stopTime = 0;
P dent = {};
void collision(float closing, P normal, AutoCar *other = nullptr) {
    if (closing < .45f)
        return;
    float severity = sat((closing - 1.4f) / 40);
    if (impact <= 0 || closing > 12) {
        if (damageMode && severity > 0) {
            damage = sat(damage + severity * .76f);
            P f = dir(yaw);
            dent = {-simd_dot(normal, side(f)), -simd_dot(normal, f)};
            if (other) {
                other->damage = sat(other->damage + severity * .72f);
                P forward = dir(other->yaw);
                other->dent = {simd_dot(normal, side(forward)), simd_dot(normal, forward)};
            }
        }
        if (closing > 3)
            impact = .2f + .24f * severity;
    }
    score = 0;
    chain = 0;
    if (closing > 8 || notice.find("NEAR MISS") == 0)
        say(closing >= 26 ? "HEAVY IMPACT" : "CONTACT", .64f);
}
void hardStop() {
    stopTime = .23f;
    speed = slip = shift = overrideTime = 0;
    if (!stick())
        gear = 1;
    brakeDemand = 1;
}
void barrierContact(P normal, float depth) {
    pos += normal * (depth + .012f);
    P motion = dir(yaw - slip) * copysignf(1, speed);
    float into = -simd_dot(motion, normal);
    if (into <= 0)
        return;
    float closing = into * fabsf(speed);
    collision(closing, normal);
    if (into > .93f && closing >= 27) {
        hardStop();
        return;
    }
    // Slide along the barrier tangent instead of repeatedly multiplying
    // longitudinal speed away while in contact.
    speed *= sqrtf(max(0.f, 1 - into * into)) * (1 - .075f * into);
    if (into < .96f) {
        P tangent = unit(motion + normal * into);
        yaw += wrap(heading(tangent + normal * .024f) - heading(motion)) - slip;
        slip = 0;
    }
}
void obstacles(P old) {
    if (hit.r >= RouteCount)
        return;
    const Road &r = w.roads[hit.r];
    int i = r.ix(floorf(hit.d / r.step));
    if (!w.rails[hit.r].empty() && w.rails[hit.r][i]) {
        P s = side(r.tan[i]);
        float before = simd_dot(old - r.pts[i], s);
        float sign = copysignf(1, before);
        if (w.rails[hit.r][i] & (sign > 0 ? 1 : 2)) {
            float width = r.w + .55f;
            float out = fabsf(before) > width ? 1 : -1;
            float after = simd_dot(pos - r.pts[i], s);
            float extent = spec().width + fabsf(simd_dot(dir(yaw), s)) * (spec().length - spec().width);
            float depth = extent - (after * sign - width) * out;
            if (depth > 0 && depth < extent + 1.85f)
                barrierContact(s * (sign * out), depth);
        }
    }
    if (hit.dist > r.w - 2.4f) {
        for (auto a : w.obstacles) {
            float limit = spec().length + a.r;
            if (simd_distance_squared(pos, a.pos) > limit * limit)
                continue;
            P f = dir(yaw);
            float reach = spec().length - spec().width;
            P closest = pos + f * clamp(simd_dot(a.pos - pos, f), -reach, reach);
            float d = simd_distance(closest, a.pos);
            if (d < a.r + spec().width)
                barrierContact(d > .0001f ? (closest - a.pos) / d : -f, a.r + spec().width - d);
        }
    }
}
// Sweep both oriented rectangles on all four separating axes. Compare
// relative displacement, so even oncoming traffic and crossing cars count.
bool vehicleContact(AutoCar &b, P old, P previous) {
    P diff = pos - b.pos, start = old - previous;
    P f = dir(yaw), h = dir(b.yaw), s = side(f), t = side(h);
    P dimensions = mode ? P{cars[b.type].length, cars[b.type].width} : trafficSize(b.type);
    float length = dimensions.x, width = dimensions.y;
    float enter = -1e6f, leave = 1, depth = 1e6f;
    P normal = {}, closest = {};
    for (P axis : {f, s, h, t}) {
        float radius = spec().length * fabsf(simd_dot(f, axis)) + spec().width * fabsf(simd_dot(s, axis)) +
                       length * fabsf(simd_dot(h, axis)) + width * fabsf(simd_dot(t, axis));
        float a = simd_dot(start, axis), delta = simd_dot(diff - start, axis);
        float overlap = radius - fabsf(a + delta);
        if (overlap < depth) {
            depth = overlap;
            closest = axis * copysignf(1, a + delta);
        }
        if (fabsf(delta) < .00001f) {
            if (fabsf(a) > radius)
                return false;
        } else {
            float next = (-a - copysignf(radius, delta)) / delta;
            if (next > enter) {
                enter = next;
                normal = axis * -copysignf(1, delta);
            }
            leave = min(leave, (-a + copysignf(radius, delta)) / delta);
        }
    }
    if (enter > leave || leave < 0)
        return false;
    P atContact = start + (diff - start) * max(enter, 0.f);
    if (enter < 0) {
        if (depth < 0)
            return false;
        normal = closest;
        pos += normal * (depth + .036f);
    } else {
        pos += normal * (.04f - (1 - enter) * simd_dot(diff - start, normal));
    }
    b.passed = true;
    P velocity = dir(yaw - slip) * speed;
    float vn = simd_dot(velocity, normal);
    float closing = max(0.f, simd_dot(h * fabsf(b.speed), normal) - vn);
    float facing = fabsf(simd_dot(normal, f));
    // A swept box detects a tiny bumper clip along the same normal as
    // a direct crash. Measure how much of the front actually overlaps
    // at first contact before applying an impulse or estimating damage.
    float across = simd_dot(atContact, s);
    float otherExtent = width * fabsf(simd_dot(t, s)) + length * fabsf(simd_dot(h, s));
    float overlap = otherExtent + spec().width - fabsf(across);
    float coverage = sat(overlap / (2 * min(spec().width, otherExtent)));
    float alignment = fabsf(simd_dot(h, f));
    bool clip = facing > .78f && coverage <= .57f && alignment > .76f;
    float engagement = facing > .62f ? .04f + .96f * smooth(coverage / .79f) : .61f;
    float impulse = closing * engagement;
    bool heavy = closing >= 37 && facing > .85f && coverage > .57f && -vn > 20 &&
                 (simd_dot(h, f) < -.65f || fabsf(b.speed) < 7 || closing > 48);
    // A sustained scrape is one damage event. Continue resolving the geometry
    // every tick so that the two vehicles can't move through each other.
    if (b.contactDelay <= 0 && impulse > .45f) {
        collision(impulse, normal, &b);
        b.contactDelay = .28f;
    }
    if (heavy) {
        hardStop();
    } else if (clip && closing > 0) {
        // Let a narrow corner scrape clear to the side. Keeping the cars
        // nose-to-tail here would charge the same impact every physics tick.
        float sign = copysignf(1, across);
        P roadSide = side(w.roads[b.road].forward(b.d));
        float sideways = simd_dot(roadSide, s) * sign;
        float correction = max(0.f, overlap) + .044f;
        float limit = w.roads[b.road].w - width;
        float shift = clamp(b.lane - .47f * sideways * correction, -limit, limit) - b.lane;
        if (fabsf(b.lane) > limit)
            shift = 0;
        b.lane += shift;
        if (!mode)
            b.shove += shift;
        b.pos += roadSide * shift;
        pos += s * (sign * (correction + sideways * shift));
        yaw += sign * copysignf(1.f, speed) * (.016f + .104f * coverage) * sat(closing / 12);
        float fraction = .15f + .59f * smooth((coverage - .18f) / .44f);
        speed = approach(speed, 0, min(fabsf(speed) * fraction, impulse * .59f));
    } else if (vn < 0 && closing > 0) {
        float loss = min(-vn, impulse * .61f);
        P remaining = velocity + normal * loss;
        speed = copysignf(simd_length(remaining) * (1 - .017f * sat(impulse / 10)), speed);
        if (simd_length(remaining) > 1)
            yaw += clamp(wrap(heading(remaining) - heading(velocity)), -.26f, .26f);
    }
    if (closing > 1) {
        b.lateralSpeed = 0;
        b.commit = 0;
        b.passing = -1;
        b.brake = 1;
        float along = simd_dot(normal, h);
        if (heavy) {
            b.speed = 0;
            b.wait = .48f;
        } else {
            float newSpeed = clamp(fabsf(b.speed) - impulse * .39f * along, 0.f,
                                   mode ? (boosted ? cars : stockCars)[b.type].vmax : 45.f);
            b.speed = copysignf(newSpeed, b.speed);
        }
        if (mode == 1 && !clip)
            b.lane = clamp(b.lane - .16f * simd_dot(normal, t), 1.1f - route().w, route().w - 1.1f);
    }
    return true;
}
void updateBots(float dt, P old) {
    if (mode == 1) {
        grid.run(bots, route(), progress, pos, speed, dt, finish(), true, nonContact());
        place = 1;
    }
    bool contact = false, nearMiss = false;
    for (auto &b : bots) {
        P previous = b.pos;
        b.contactDelay = max(0.f, b.contactDelay - dt);
        if (mode == 1) {
            if (b.d > progress)
                place++;
        } else {
            if (b.contactDelay == 0 && b.shove != 0) {
                float before = b.shove;
                b.shove = approach(b.shove, 0, dt * .63f);
                b.lane += b.shove - before;
            }
            b.brake = approach(b.brake, b.wait > 0 ? 1.f : 0.f, 5.f * dt);
            b.wait = max(0.f, b.wait - dt);
            if (b.wait <= 0)
                b.speed = approach(b.speed, b.cruise, dt * 4);
            b.d += dt * b.speed;
        }
        locate(b);
        if (mode && b.d >= finish())
            continue;
        // After the timed start or a menu toggle, re-enable contact
        // per pair only when their bodies are safely separated.
        if (mode) {
            b.phased = nonContact() || (b.phased && simd_distance_squared(pos, b.pos) < 36);
            if (b.phased)
                continue;
        }
        if (simd_distance_squared(pos, b.pos) > 81) {
            if (!mode)
                b.passed = false;
            continue;
        }
        if (vehicleContact(b, old, previous)) {
            contact = true;
            continue;
        }
        if (!mode && !b.passed && speed > 30) {
            P delta = pos - b.pos, f = dir(b.yaw);
            float sideDistance = fabsf(simd_dot(delta, side(f)));
            float dz = simd_dot(delta, f);
            // Pay only once both bumpers have cleared one another.
            if (sideDistance < 3.9f && sideDistance > spec().width + .99f &&
                fabsf(dz) > spec().length + 2.32f && fabsf(dz) < 6.7f &&
                dz * simd_dot(dir(yaw) * speed - f * fabsf(b.speed), f) > 0) {
                nearMiss = true;
                b.passed = true;
            }
        }
    }
    if (nearMiss && !contact && impact <= 0) {
        score += 350;
        chain = 4;
        say("NEAR MISS    +350");
    }
}
