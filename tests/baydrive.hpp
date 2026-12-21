#pragma once
// Fixed inputs and traffic for the moving Bay City regression and the
// corresponding preview. Uses the same assists, orbit input and traffic
// integration as a drive started in the garage.
void startBayRun() {
    game.car = F8;
    game.track = City;
    game.quality = 3;
    game.mode = 0;
    game.line = 2;
    game.traffic = 3;
    game.steering = 0;
    game.braking = 1;
    game.start();
    auto &road = game.route();
    game.spawn(24, -road.laneCenter());
    game.speed = 7.1;
    game.bots.clear();
    auto place = [&](int body, float at, float speed, bool outer) {
        AutoCar car = {{}, 0, speed, at, -copysignf(road.laneCenter(outer), speed), City, body};
        car.cruise = speed;
        game.locate(car);
        game.bots.push_back(car);
    };
    place(4, 45, 9.5, true);
    place(5, 123, 10.1, true);
    place(3, 228, 9.62, true);
    place(8, 355, 10, true);
    place(7, 293, 12.44, false);
    place(7, 107, -12.5, false);
    place(8, 149, -10.6, true);
    place(6, 206, -12.5, false);
    place(3, 251, -10.6, true);
    place(4, 303, -12.5, false);
    place(5, 368, -10.6, true);
    place(8, 459, -12.5, false);
}
void bayRunStep(int i) {
    float t = i / 60.f;
    game.in.gas = t < 2.87f ? .58f : t < 7.6f ? .094f : t < 10.8f ? .299f : .051f;
    float yaw = .598f * smooth((t - 1.f) / 1.67f) - .598f * smooth((t - 2.67f) / 1.94f) -
                .626f * smooth((t - 5.6f) / 1.32f) + .626f * smooth((t - 7.3f) / 1.86f);
    // The stick applies angular velocity. A small hold keeps the camera
    // off center until the player begins to return it to the chase position.
    float axis = wrap(game.orbit - yaw) * 60 / 3.95f;
    if (fabsf(yaw) > .02 && fabsf(axis) < .003f)
        axis = .003f;
    game.in.right = {clamp(axis, -1.f, 1.f), 0};
    game.tick(1.f / 120);
    game.tick(1.f / 120);
}
int runBay() {
    startBayRun();
    engine.setup(game, MTLCreateSystemDefaultDevice(), shader());
    constexpr int n = 720;
    id<MTLTexture> surface[3];
    id<MTLCommandBuffer> ring[3];
    for (auto &s : surface) {
        s = engine.texture(2560, 1440, true);
        auto cb = engine.draw(game, s);
        [cb waitUntilCompleted];
        if (cb.error)
            return 2;
    }
    vector<double> cost;
    double start = CACurrentMediaTime();
    int late = 0;
    for (int i = 0; i < n + 3; ++i)
        @autoreleasepool {
            if (i >= 3) {
                auto cb = ring[i % 3];
                [cb waitUntilCompleted];
                if (cb.error)
                    return 3;
                double duration = (cb.GPUEndTime - cb.GPUStartTime) * 1000;
                cost.push_back(duration);
                late += duration > 1000. / 60;
            }
            if (i >= n)
                continue;
            bayRunStep(i);
            if (game.impact > .04f)
                return 4;
            ring[i % 3] = engine.draw(game, surface[i % 3]);
        }
    double wall = CACurrentMediaTime() - start;
    sort(cost.begin(), cost.end());
    fprintf(stderr,
            "Ultra 2560 x 1440 Bay City, 720 frames of simulated driving, 11 traffic cars. %.1f offscreen "
            "frames/s. GPU median %.2f ms p95 %.2f ms p99 %.2f ms max %.2f ms, %d over 16.67 ms. Final "
            "distance %.1f m.\n",
            n / wall, cost[n / 2], cost[n * 95 / 100], cost[n * 99 / 100], cost.back(), late, game.hit.d);
    return 0;
}
