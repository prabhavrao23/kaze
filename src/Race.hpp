#pragma once
// Pace is set before the lights go out. No distance-to-player term.
// Fractions apply to each driver's own limits. Keeping the last rows close
// in outright speed makes the differences in entry, line and exit matter.
struct RacePace {
    float straight, corner, braking, acceleration, line, attack, variation;
};
constexpr RacePace policy[] = {
    {.61, .52, .42, .47, .20, .12, .084},      {.69, .60, .51, .56, .32, .19, .075},
    {.77, .69, .60, .65, .46, .28, .067},      {.85, .77, .69, .74, .59, .42, .058},
    {.915, .838, .775, .825, .72, .57, .046},  {.957, .895, .85, .897, .84, .71, .035},
    {.981, .936, .909, .948, .924, .83, .024}, {.987, .954, .935, .962, .961, .928, .015},
    {.9975, .981, .973, .984, .998, 1, .006}};
static_assert(size(policy) == difficultyCount);
struct Entry {
    float d = 0, x = 0, v = 0, vx = 0;
    bool present = true;
};
struct RacePlan {
    vector<float> caps, exitPace, bend;
    TrackCar car, category;
    int gears = 1;
    float ratios[10]{};
    float acceleration = 0, brake = 0, top = 0, precision = 0, attack = 0, preference = 0, surface = 1;
    float stopAt(float v) const { return car.stopping(v) * surface; }
    float power(float v) const { return min(car.power(v), category.power(v)) * acceleration; }
    float load(float curvature, float v) const { return sat(curvature * v * v / (car.grip(v) * surface)); }
    void make(const Road &r, const Spec &c, const Spec &player, int level, int driver, bool gravel,
              int trafficDir = 0) {
        bool guide = driver < 0;
        RacePace tune = guide ? RacePace{1, .985f, .951f, 1, 1, 1, 0} : policy[level];
        // Independent strengths per seat. No permanent handicap for a back-row starter.
        auto trait = [&](int stride) { return (max(0, driver) * stride % rivals) / float(rivals - 1); };
        float lineLoss = tune.variation * trait(7), brakeLoss = tune.variation * trait(5);
        float exitLoss = tune.variation * trait(3);
        car = TrackCar::from(c);
        category = TrackCar::from(player);
        // A stronger donor can enter a lower category with reduced power and
        // downforce. A weaker donor is never given additional grip or speed.
        car.tune.tyre = min(car.tune.tyre, category.tune.tyre);
        car.tune.aero = min(car.tune.aero, category.tune.aero);
        car.tune.brake = min(car.tune.brake, category.tune.brake);
        car.tune.brakeAero = min(car.tune.brakeAero, category.tune.brakeAero);
        top = min(c.vmax, player.vmax) * tune.straight * (1 - .24f * exitLoss);
        acceleration = tune.acceleration * (1 - exitLoss);
        brake = tune.braking * (1 - brakeLoss);
        precision = tune.line * (1 - lineLoss);
        preference = driver % 2 ? 1 : -1;
        attack = tune.attack * (1 - exitLoss);
        surface = gravel ? .81f : 1.f;
        gears = c.gears;
        copy_n(c.tops, gears, ratios);
        int n = r.count();
        caps.resize(n);
        bend.resize(n);
        // Sample the selected line, not just the centreline of the road.
        // Curvature is measured in world space. A tighter inside path costs
        // grip even when the route's centreline is comparatively straight.
        int h = max(2, int(roundf(9 / r.step)));
        auto offset = [&](int i) {
            return side(r.tan[i]) * (trafficDir ? -trafficDir * r.laneCenter() : r.line[i] * precision);
        };
        vector<float> arc(n);
        for (int i = 0; i < n; i++) {
            int prev = r.ix(i - h), next = r.ix(i + h);
            P back = r.pts[i] - r.pts[prev] + offset(i) - offset(prev);
            P ahead = r.pts[next] - r.pts[i] + offset(next) - offset(i);
            float span = max(r.step, .5f * (simd_length(back) + simd_length(ahead)));
            bend[i] = fabsf(wrap(heading(ahead) - heading(back))) / span;
            arc[i] = clamp(span / h, .65f * r.step, 1.38f * r.step);
            float corner = car.cornerSpeed(bend[i], surface);
            // A speed reserve applies to bends, never to a power-limited straight.
            float effort = smooth(load(bend[i], top));
            caps[i] = clamp(corner * mixf(1, tune.corner * (1 - lineLoss), effort), 6.f, top);
        }
        // Plan backwards through the lap seam. Reserve lateral grip as
        // turn-in begins, then progressively release pressure to the apex.
        for (int i = 2 * n - 1; i >= 0; --i) {
            int j = trafficDir < 0 ? n - 1 - i % n : i % n;
            int next = r.ix(j + (trafficDir < 0 ? -1 : 1));
            float out = caps[next];
            if (caps[j] <= out)
                continue;
            float delta = 2 * arc[j] * stopAt(out) * brake;
            float entry = min(caps[j], sqrtf(out * out + delta));
            for (int it = 0; it < 2; ++it) {
                float demand = (load(bend[j], entry) + load(bend[next], out)) * .5f;
                entry = min(caps[j], sqrtf(out * out + delta * TrackCar::brakeRoom(demand)));
            }
            caps[j] = entry;
        }
        if (trafficDir)
            return;
        // Reachable exit speeds are used to judge a pass. The brakes only
        // respond to the backward envelope so a good exit still earns time.
        exitPace = caps;
        for (int i = 0; i < 2 * n; ++i) {
            int j = i % n, next = (j + 1) % n;
            float v = exitPace[j];
            if (exitPace[next] <= v)
                continue;
            float a = min(power(v), surface * car.powerRoom(v, load(bend[j], v)));
            exitPace[next] = min(exitPace[next], sqrtf(v * v + 2 * arc[j] * a));
        }
    }
    static float sample(const vector<float> &v, const Road &r, float d) {
        float t = d / r.step;
        int i = floorf(t);
        return mixf(v[r.ix(i)], v[r.ix(i + 1)], t - i);
    }
    float target(const Road &r, float d) const { return sample(caps, r, d); }
    float flying(const Road &r, float d) const { return sample(exitPace, r, d); }
    float turn(const Road &r, float d) const { return sample(bend, r, d); }
};
struct Grid {
    RacePlan plans[rivals], guide;
    // Free drive stays in the left lane, in either direction. Only the path
    // changes. Use the same tyre model and brake planning as the race line.
    RacePlan lanes[RouteCount][2];
    int preparedCar = -1;
    float preparedLimit = 0;
    void prepareRoads(const World &w, const Spec &c) {
        if (preparedCar == c.id && preparedLimit == c.vmax)
            return;
        for (int road = 0; road < RouteCount; road++)
            for (int sign : {-1, 1})
                lanes[road][sign > 0].make(w.roads[road], c, c, 0, -1, road == Outback, sign);
        preparedCar = c.id;
        preparedLimit = c.vmax;
    }
    static float slipstream(float gap, float lateral, float speed) {
        if (gap <= 5 || gap >= 39 || speed <= 17)
            return 0;
        return sat((39 - gap) / 22) * sat(1 - fabsf(lateral) * .59f);
    }
    float tow = 0, passFlash = 0, sideLeft = 0, sideRight = 0;
    int overtakes = 0, corrections = 0, passes = 0;
    void setup(vector<AutoCar> &bots, const Road &r, int track, int car, int difficulty,
               bool boosted = true) {
        const auto &cars = boosted ? automaticCars : stockAutomaticCars;
        tow = passFlash = sideLeft = sideRight = 0;
        overtakes = corrections = passes = 0;
        const auto &player = cars[car];
        guide.make(r, player, player, difficulty, -1, track == Outback);
        vector<int> eligible;
        auto entry = TrackCar::from(player);
        for (int t = 0; t < CarCount; t++) {
            auto option = TrackCar::from(cars[t]);
            if (cars[t].vmax < player.vmax * .987f || cars[t].vmax > player.vmax * 1.17f)
                continue;
            bool close = true;
            for (float u : {.23f, .48f, .7f, .88f}) {
                float v = player.vmax * u;
                close &= option.grip(v) >= entry.grip(v) * .966f &&
                         option.stopping(v) >= entry.stopping(v) * .955f &&
                         option.power(v) >= entry.power(v) * .946f;
            }
            if (close)
                eligible.push_back(t);
        }
        for (int i = 0; i < rivals; i++) {
            // Start eighth, with a staggered field both ahead and behind.
            int slot = i < 7 ? i : i + 1;
            float x = slot % 2 ? -2.08f : 2.08f;
            float d = (7 - slot) * gridSpacing;
            int type = eligible[(i + 1 + track) % eligible.size()];
            if (i == 0 || i == 2)
                type = car;
            AutoCar b = {{}, 0, 0, d, x, track, type};
            b.passed = d < 0;
            b.line = x;
            b.wait = .21f + .065f * (difficultyCount - 1 - difficulty) +
                     (.008f + .005f * (difficultyCount - 1 - difficulty)) * ((i * 7) % rivals);
            plans[i].make(r, cars[type], player, difficulty, i, track == Outback);
            bots.push_back(b);
        }
    }
    void run(vector<AutoCar> &bots, const Road &r, float progress, P player, float speed, float dt,
             float length, bool interact = true, bool ghost = false) {
        // Compare road positions modulo a lap for traffic, and use unwrapped
        // race distance for the standings and the pass notification.
        auto separationOnTrack = [&](float amount) {
            return fabsf(amount) < r.length * .5f ? amount : amount - roundf(amount / r.length) * r.length;
        };
        Entry all[gridSize];
        for (int i = 0; i < rivals; i++) {
            auto &b = bots[i];
            all[i] = {b.d, b.lane, b.speed, b.lateralSpeed, b.d < length};
        }
        float lateral = simd_dot(player - r.at(progress), side(r.forward(progress)));
        all[rivals] = {progress, lateral, max(0.f, speed), 0,
                       interact && !ghost && fabsf(lateral) < r.w + .6f};
        tow = sideLeft = sideRight = 0;
        passFlash = max(0.f, passFlash - dt);
        for (int i = 0; i < rivals; i++) {
            AutoCar &b = bots[i];
            auto &plan = plans[i];
            all[rivals].present = interact && !ghost && !b.phased && fabsf(lateral) < r.w + .6f;
            if (b.d >= length) {
                b.d += dt * b.speed;
                continue;
            }
            b.wait -= dt;
            if (b.wait > 0)
                continue;

            const float half = min(6.68f, r.w - 1.12f);
            const float k = r.curve[r.ix(int(floorf(b.d / r.step)))];
            const float arc = clamp(1 - k * b.lane, .65f, 1.4f);
            const float entry = smooth((b.d - 28) / 118);
            const float nextD = b.d + b.speed * dt / arc;
            const float want = plan.target(r, nextD);
            const float stopping = plan.stopAt(b.speed);
            const float curvature = plan.turn(r, b.d);
            // Preserve the two start files while accelerating. Move onto the
            // racing line as space opens up, using its tangent as feed-forward.
            auto path = [&](float d) {
                return mixf(b.line,
                            r.lateral(d) * plan.precision + plan.preference * (1 - plan.precision) * 1.2f,
                            smooth((d - 28) / 118));
            };
            float desired = path(b.d);
            float feed = (path(b.d + 2) - path(b.d - 2)) * .25f * b.speed / arc;
            float gap = 1e6;
            int front = -1;
            float dz[gridSize];
            for (int j = 0; j < gridSize; ++j) {
                dz[j] = separationOnTrack(all[j].d - b.d);
                if (j == i || !all[j].present || dz[j] <= 0 || dz[j] >= gap)
                    continue;
                if (fabsf(all[j].x - b.lane) < 2.45f) {
                    gap = dz[j];
                    front = j;
                }
            }
            b.commit = max(0.f, b.commit - dt);
            if (b.passing != -1) {
                int j = b.passing;
                bool blocked = dz[j] > 5 && half - all[j].x * b.passSide < 2.62f;
                if (!all[j].present || blocked || dz[j] < -9 || dz[j] > 62 || (b.commit <= 0 && dz[j] > 10)) {
                    if (dz[j] < -9)
                        passes++;
                    b.passing = -1;
                    b.commit = 1.1f;
                }
            }
            // A late-braking car closing on a normal braking zone isn't a
            // passing opportunity. Compare pace at the same *future* station.
            if (b.passing < 0 && b.commit <= 0 && front >= 0 &&
                gap < max(16 + 25 * plan.attack, b.speed * 1.4f)) {
                auto a = all[front];
                // Compare the lead car with the speed attainable here, not
                // a theoretical top speed at the start of a short straight.
                float ahead = a.d + max(14.f, b.speed * .61f);
                float surplus = plan.flying(r, a.d) - a.v;
                float advantage =
                    front == rivals ? surplus : plan.flying(r, ahead) - plans[front].flying(r, ahead);
                float closing = b.speed - a.v;
                bool obstruction = a.v < b.speed * .51f || (front == rivals && a.v < 3 && b.d > 4);
                float remaining = plan.target(r, b.d + max(25.f, b.speed * .88f));
                bool exitRun = remaining > b.speed * .95f && closing > 3.1f - 2.45f * plan.attack &&
                               (surplus > .85f || advantage > .6f) &&
                               gap < 13 + closing * 3.1f + plan.attack * 5;
                // Commit on the brakes only if overlap can be established
                // before turn-in. Do not dive at an occupied apex.
                bool outBrake = plan.attack > .68f && closing > 2.4f && gap < 8 + closing * 1.2f &&
                                surplus > 2.1f && plan.load(curvature, b.speed) < .48f &&
                                plan.load(plan.turn(r, ahead), min(a.v, remaining)) < .70f;
                bool towRun = front == rivals && plan.attack > .78f && gap < 16 && closing > .46f &&
                              surplus > .62f && remaining > b.speed * .975f;
                if (obstruction || (entry > .67f && (exitRun || outBrake || towRun) && gap > 6)) {
                    float best = -100, sideChoice = 0;
                    for (float s : {-1.f, 1.f}) {
                        float lane = a.x + s * 2.98f + clamp(a.vx * .28f, -.65f, .65f);
                        if (fabsf(lane) > half || half - s * a.x < 2.72f)
                            continue;
                        float rating = 7 - fabsf(lane - path(a.d + 10)) * .38f + s * plan.preference * .36f;
                        // Require a clear corridor ahead and account for a
                        // faster driver behind who has already pulled out.
                        for (int j = 0; j < gridSize; j++)
                            if (j != front && j != i && all[j].present) {
                                float rear = -9.f - max(0.f, all[j].v - b.speed) * 1.2f;
                                float next = dz[j] + (all[j].v - b.speed) * .70f;
                                float future = all[j].x + clamp(all[j].vx * .46f, -1.8f, 1.8f);
                                if ((dz[j] > rear && dz[j] < gap + 9 && fabsf(all[j].x - lane) < 2.62f) ||
                                    (next > -7 && next < gap + 6 && fabsf(future - lane) < 2.62f))
                                    rating -= 32;
                            }
                        if (rating > best) {
                            sideChoice = s;
                            best = rating;
                        }
                    }
                    if (best > 0) {
                        b.passing = front;
                        b.commit = 3.3f;
                        b.passSide = sideChoice;
                    }
                }
            }
            if (b.passing >= 0) {
                auto a = all[b.passing];
                // Keep the passing lane until the rear bumper is clear.
                float edge = a.x + b.passSide * 3.04f;
                desired = clamp(b.passSide > 0 ? max(edge, desired) : min(edge, desired), -half, half);
                if (desired == edge || fabsf(desired) >= half)
                    feed = 0;
            }
            float low = -half, high = half;
            float limit = want, drafting = 0;
            for (int j = 0; j < gridSize; j++)
                if (i != j && all[j].present) {
                    float dx = all[j].x - b.lane, dist = dz[j], span = fabsf(dx);
                    float closing = b.speed - all[j].v;
                    // Hold parallel paths when overlapped, including through
                    // corner entry. Leave space for a car that is closing fast.
                    float overlap = j == rivals ? 5.9f : 10.f;
                    if (span > 1.11f &&
                        fabsf(dist) < overlap + .77f * max(0.f, copysignf(1, dist) * closing)) {
                        if (dx > 0)
                            high = min(high, all[j].x - 2.68f);
                        else
                            low = max(low, all[j].x + 2.68f);
                    }
                    if (dist <= 0 || dist > max(65.f, b.speed * 1.8f))
                        continue;
                    float projected = dx + clamp((all[j].vx - b.lateralSpeed) * .36f, -1.4f, 1.4f);
                    if (span >= 2.56f && (fabsf(projected) >= 2.30f || dist < 9))
                        continue;
                    // Speed-dependent following distance in metres. A committed
                    // pass may close the gap once the escape lane is clear.
                    drafting = max(drafting, slipstream(dist, span, b.speed));
                    float margin = 6.75f + b.speed * (.39f - .247f * plan.attack);
                    if (j == rivals)
                        margin -= plan.attack * (.36f + b.speed * .072f);
                    if (b.passing == j) {
                        float need = max(0.f, closing);
                        // Keep enough distance to brake if the gap closes while
                        // changing lanes. Never release the brakes just because
                        // a manoeuvre has been requested.
                        float clear = 8.0f + need * (.64f + max(0.f, 2.65f - span) / 4.2f) +
                                      need * need / (2 * stopping);
                        if (dist > clear &&
                            (span > 2.18f || dist > 7 + need * min(1.55f, b.speed / stopping)))
                            continue;
                    }
                    float v = all[j].v;
                    float spare = dist - margin;
                    // Avoid compounding a leader's braking through the pack.
                    // Allow a gap to compress in a braking zone, keeping a
                    // minimum stopping distance when a rival checks up.
                    float follow = v + spare * (spare < 0 ? 1.12f : .91f);
                    if (closing > 0 && dist < 7.f + closing * .84f + closing * closing / (2 * stopping))
                        follow = min(follow, v - 1);
                    float safe = sqrtf(v * v + 2 * stopping * max(0.f, dist - 6.66f));
                    limit = min(limit, max(0.f, min(follow, safe)));
                }
            float oldLane = b.lane;
            if (low <= high) {
                float aim = clamp(desired, low, high);
                if (aim != desired)
                    feed = 0;
                float rate = min(b.speed * .36f, 6.1f + plan.attack * 2.3f);
                float steer = clamp(feed + (aim - b.lane) * 3.55f, -rate, rate);
                b.lateralSpeed = approach(b.lateralSpeed, steer, dt * (10 + plan.attack * 12));
                float lane = clamp(b.lane + b.lateralSpeed * dt, -half, half);
                b.lane = approach(lane, clamp(lane, low, high), dt * min(5.f, b.speed * .27f));
                if ((b.lane <= low && b.lateralSpeed < 0) || (b.lane >= high && b.lateralSpeed > 0))
                    b.lateralSpeed = 0;
            } else
                b.lateralSpeed = 0;
            // A compromised line loses corner speed. Do not penalise a
            // legitimate alternate line on a straight.
            float deviation = sat(fabsf(b.lane - path(b.d)) * .25f);
            float load = plan.load(curvature, b.speed);
            float turnCost = smooth(load) * deviation;
            limit *= 1 - .065f * turnCost;
            // The same power curve, gear interruptions, combined grip and
            // braking limits as the player's car, with a modest tow in line.
            b.gearCut = max(0.f, b.gearCut - dt);
            if (b.gearCut <= 0) {
                if (b.ratio < plan.gears && b.speed > plan.ratios[b.ratio - 1] * .97f) {
                    ++b.ratio;
                    b.gearCut = .078f;
                } else if (b.ratio > 1 && b.speed < plan.ratios[b.ratio - 2] * .78f) {
                    --b.ratio;
                    b.gearCut = .068f;
                }
            }
            float coast = 1.12f + .021f * plan.car.vmax * powf(b.speed / plan.car.vmax, 2);
            float force = plan.power(b.speed);
            force = b.gearCut > 0 ? -coast : force + (force + coast - .78f) * .14f * drafting;
            force = min(force, plan.surface * plan.car.powerRoom(b.speed, load));
            if (b.road == Outback)
                force -= .48f + b.speed * .036f;
            float before = b.speed;
            float decel = stopping * TrackCar::brakeRoom(min(.995f, load));
            if (limit < want)
                decel = stopping; // traffic takes priority
            if (limit >= b.speed)
                b.speed = min(limit, max(0.f, b.speed + dt * force));
            else
                b.speed = max(limit, b.speed - dt * decel);
            b.brake = approach(b.brake, (before - b.speed) > coast * dt ? 1.f : 0.f, dt * 13);
            float sideSpeed = (b.lane - oldLane) / dt;
            b.d += dt * sqrtf(max(0.f, b.speed * b.speed - sideSpeed * sideSpeed)) / arc;
            b.steer = approach(b.steer, atan2f(sideSpeed, max(8.f, b.speed)), dt * .79f);
        }
        // Resolve at the rear car first. Use the new positions to avoid overlapping
        // bodywork when two drivers converge on the same apex.
        for (int pass = 0; pass < 3; pass++)
            for (int i = 0; i < rivals; i++)
                for (int j = i + 1; j < rivals; j++) {
                    AutoCar *a = &bots[i], *b = &bots[j];
                    if (a->d >= length || b->d >= length || fabsf(a->lane - b->lane) > 2.09f)
                        continue;
                    float gap = separationOnTrack(a->d - b->d);
                    if (fabsf(gap) > 5.3f)
                        continue;
                    if (gap < 0) {
                        swap(a, b);
                        gap = -gap;
                    }
                    float separation = cars[a->type].length + cars[b->type].length + .23f;
                    if (gap < separation) {
                        corrections++;
                        b->d -= separation - gap;
                        b->speed = min(b->speed, a->speed);
                    }
                }
        for (auto &b : bots) {
            if (b.d >= length)
                continue;
            float dz = separationOnTrack(b.d - progress), dx = b.lane - lateral;
            if (!ghost && !b.phased)
                tow = max(tow, slipstream(dz, dx, speed));
            if (fabsf(dz) < 5.4f && fabsf(dx) < 5 && fabsf(dx) > 1.1f)
                (dx < 0 ? sideLeft : sideRight) = 1;
            dz = b.d - progress;
            if (dz > 2.6f)
                b.passed = false;
            if (!b.passed && dz < -2.6f) {
                if (interact && progress > 6 && speed > 3) {
                    passFlash = .87f;
                    overtakes++;
                }
                b.passed = true;
            }
        }
    }
};
