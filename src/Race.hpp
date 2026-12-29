#pragma once
// Driving policy measured in SI units. Pacing is fixed before the lights go out.
// There is no distance-to-player term in the lap plan.
struct RacePace {
    float straight, corner, braking, acceleration, line, attack, variation;
};
// Each tier uses more of the car's steering range, gets on power sooner,
// and has less pace variation across the grid. Braking is in m/s².
constexpr RacePace policy[] = {
    {.728f, .62f,  8.6f,  .65f, .39f, .31f, 1.f},
    {.798f, .70f, 11.2f,  .73f, .51f, .43f, .92f},
    {.858f, .78f, 13.9f,  .81f, .63f, .56f, .84f},
    {.914f, .85f, 16.6f,  .88f, .75f, .68f, .75f},
    {.951f, .879f,19.8f,  .93f, .84f, .79f, .64f},
    {.978f, .922f,23.2f,  .96f, .91f, .87f, .52f},
    {.990f, .938f,24.1f,  .98f, .96f, .93f, .38f},
    {.997f, .962f,25.4f, .993f, .99f, .97f, .20f},
    {1.f,  .996f,26.4f,   1.f, 1.f,  1.f,  .08f}};
static_assert(size(policy) == difficultyCount);
struct Entry {
    float d = 0, x = 0, v = 0, vx = 0;
    bool present = true;
};
// The player guide is independent of opponent difficulty.
struct RacePlan {
    vector<float> caps;
    float surface = 1;
    void make(const Road &r, const Spec &c, bool gravel, int trafficDir = 0) {
        auto car = TrackCar::from(c);
        float top = c.vmax;
        surface = gravel ? .81f : 1.f;
        auto load = [&](float k, float v) { return sat(k * v * v / (car.grip(v) * surface)); };
        int n = r.count();
        caps.resize(n);
        vector<float> bend(n);
        // Sample the selected line, not just the centreline of the road.
        // Curvature is measured in world space. A tighter inside path costs
        // grip even when the route's centreline is comparatively straight.
        int h = max(2, int(roundf(9 / r.step)));
        auto offset = [&](int i) {
            return side(r.tan[i]) * (trafficDir ? -trafficDir * r.laneCenter() : r.line[i]);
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
            caps[i] = clamp(corner * mixf(1, .985f, effort), 6.f, top);
        }
        // Plan backwards through the lap seam. Reserve lateral grip as
        // turn-in begins, then progressively release pressure to the apex.
        for (int i = 2 * n - 1; i >= 0; --i) {
            int j = trafficDir < 0 ? n - 1 - i % n : i % n;
            int next = r.ix(j + (trafficDir < 0 ? -1 : 1));
            float out = caps[next];
            if (caps[j] <= out)
                continue;
            float delta = 2 * arc[j] * car.stopping(out) * surface * .951f;
            float entry = min(caps[j], sqrtf(out * out + delta));
            for (int it = 0; it < 2; ++it) {
                float demand = (load(bend[j], entry) + load(bend[next], out)) * .5f;
                entry = min(caps[j], sqrtf(out * out + delta * TrackCar::brakeRoom(demand)));
            }
            caps[j] = entry;
        }
    }
    static float sample(const vector<float> &v, const Road &r, float d) {
        float t = d / r.step;
        int i = floorf(t);
        return mixf(v[r.ix(i)], v[r.ix(i + 1)], t - i);
    }
    float target(const Road &r, float d) const { return sample(caps, r, d); }
};
struct RivalPlan {
    vector<float> caps, exitPace;
    int gears = 1;
    float ratios[10]{}, vmax = 0, grip = 0;
    float load(float curvature, float v) const {
        return sat(fabsf(curvature) * v * v / (grip + 9.5f * smooth((v - 28) / 61)));
    }
    float flying(const Road &r, float d) const { return RacePlan::sample(exitPace, r, d); }
    float turn(const Road &r, float d) const { return RacePlan::sample(r.raceCurve, r, d); }
    float acceleration = 0, brake = 0, top = 0, precision = 0, attack = 0, preference = 0;
    void make(const Road &r, const Spec &c, const Spec &player, int level, int driver, bool gravel) {
        gears = c.gears;
        copy_n(c.tops, gears, ratios);
        vmax = c.vmax;
        grip = c.grip;
        RacePace tune = policy[level];
        float talent = 1.f - tune.variation * (.0048f * driver + .0025f * ((driver * 5) % 4));
        // Match the performance class at entry, keeping each model under its own limiter.
        top = min(c.vmax, player.vmax * 1.032f) * tune.straight * (.68 + .32 * talent);
        acceleration = min(c.accel, player.accel * 1.042f) * tune.acceleration * talent;
        brake = tune.braking * (c.cylinders == 4 ? .87f : 1.f);
        precision = tune.line * talent;
        preference = driver % 2 ? 1 : -1;
        attack = tune.attack * talent;
        caps.resize(r.count());
        for (int i = 0; i < r.count(); i++) {
            float k = max(.0001f, fabsf(mixf(r.curve[i], r.raceCurve[i], precision)));
            float v = sqrtf(c.grip / k);
            for (int it = 0; it < 3; it++) {
                // Standard steering gives the player more lock in low-speed turns.
                float response = 1.04f + .14f * (1 - smooth((v - 22) / 55));
                float lateral = response * (c.grip + 9.5f * smooth((v - 28) / 61)) * v / sqrtf(v * v + 105);
                v = sqrtf(lateral * (gravel ? .81f : 1.f) / k);
            }
            // Leave room to rotate the car through the slowest turns.
            caps[i] = clamp(v * tune.corner * talent, 7.5f, top);
        }
        // Propagate the braking distance backward over the start/finish seam.
        for (int i = 2 * r.count() - 1; i >= 0; i--) {
            float next = caps[r.ix(i + 1)];
            int j = r.ix(i);
            // Fade brake pressure as lateral load builds towards the apex.
            float lateral =
                sat(fabsf(r.raceCurve[j]) * next * next / (c.grip + 9.5f * smooth((next - 28) / 61)));
            float available = brake * sqrtf(1 - .65f * lateral * lateral);
            caps[j] =
                min(caps[j], sqrtf(next * next + 2 * available * r.step * mixf(1, r.raceArc[j], precision)));
        }
        // Forecast reachable exit speed only for deciding when to pass.
        // The Build 9 braking envelope above sets the actual pace.
        exitPace = caps;
        for (int i = 0; i < 2 * r.count(); ++i) {
            int j = r.ix(i), next = r.ix(i + 1);
            float v = exitPace[j];
            float a = driveForce(acceleration, top, v);
            float arc = r.step * mixf(1, r.raceArc[j], precision);
            exitPace[next] = min(exitPace[next], sqrtf(v * v + 2 * arc * a));
        }
    }
    float target(const Road &r, float d) const { return RacePlan::sample(caps, r, d); }
};

struct Grid {
    RivalPlan plans[rivals];
    RacePlan guide;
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
                lanes[road][sign > 0].make(w.roads[road], c, road == Outback, sign);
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
        guide.make(r, cars[car], track == Outback);
        vector<int> eligible;
        const auto &player = cars[car];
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
            b.wait = .032f * (difficultyCount - 1 - difficulty) +
                     policy[difficulty].variation * (.022f * i + .01f * ((i * 3) % 4));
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
            const float want = plan.target(r, b.d);
            const float stopping = plan.brake;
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
                // On a long straight a car at its limiter may hold up a faster
                // rival once their speeds equalise. Pull out before losing the tow.
                bool dragPass = front != rivals && plan.attack > .95f && gap < 24 &&
                                a.v > plans[front].top * .97f && closing > -.1f &&
                                advantage > 1.f && remaining > a.v + 1;
                if (obstruction || (entry > .67f && (exitRun || outBrake || towRun || dragPass) && gap > 6)) {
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
                    if (j != rivals)
                        margin -= b.speed * .042f * smooth((plan.attack - .96f) / .04f);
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
            limit *= 1 - .1f * sat(fabsf(k) * 75) * sat(fabsf(b.lane - path(b.d)) * .29f);
            // Apply the gear interruption and slipstream before imposing the planned speed.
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
            float coast = 1.12f + .021f * plan.vmax * powf(b.speed / plan.vmax, 2);
            float force = driveForce(plan.acceleration, plan.top, b.speed);
            force = b.gearCut > 0 ? -coast : force + (force + coast - .78f) * .14f * drafting;
            if (b.road == Outback)
                force -= .48f + b.speed * .036f;
            float before = b.speed;
            if (limit >= b.speed)
                b.speed = min(limit, max(0.f, b.speed + dt * (b.gearCut > 0 ? force : max(.43f, force))));
            else
                b.speed = max(limit, b.speed - dt * plan.brake * 1.1f);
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
