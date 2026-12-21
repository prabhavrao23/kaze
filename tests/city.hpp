#pragma once
// Two high-contrast surfaces use the regular Metal scene pipeline. Draw the
// hidden one last half the time so an equal-depth tie is observable.
int wallReadback() {
    auto target = engine.texture(640, 360, true);
    auto original = engine.scenery;
    auto chunks = std::move(engine.land.chunks);
    auto plants = std::move(engine.plantGroups);
    game.bots.clear();
    game.spawn(90, -1);
    game.quality = 3;
    int failures = 0, n = 0;
    for (int i = 0; i < 72; i++)
        @autoreleasepool {
            game.orbit = i * (kPi / 36.f);
            engine.prep(game, 640.f / 360);
            auto &f = engine.frame;
            float d = 205 + (i % 12) * 32.f;
            V center = f.eye + (f.front + f.vertical * .5f) * d;
            V across = unit(f.right) * 17, vertical = unit(f.vertical) * 15;
            Mesh m;
            for (int j = 0; j < 2; j++) {
                bool far = (j + i) % 2;
                V p = center + f.front * (far ? .035f : 0.f);
                m.quad(p - across + vertical, p + across + vertical, p + across - vertical,
                       p - across - vertical, far ? rgb(0x00ff00) : rgb(0xff0000), 6);
            }
            engine.scenery = [engine.device newBufferWithBytes:m.verts.data()
                                                        length:m.verts.size() * sizeof(Vertex)
                                                       options:MTLResourceStorageModeShared];
            engine.land.chunks = {{center, 25, 0, 12}};
            auto cb = engine.draw(game, target);
            [cb waitUntilCompleted];
            if (cb.error)
                return 8;
            uint8_t pixels[7][7][4];
            [target getBytes:pixels bytesPerRow:28 fromRegion:MTLRegionMake2D(317, 87, 7, 7) mipmapLevel:0];
            for (auto &row : pixels)
                for (auto &p : row) {
                    ++n;
                    failures += p[2] < p[1] + 12;
                }
        }
    engine.scenery = original;
    engine.land.chunks = std::move(chunks);
    engine.plantGroups = std::move(plants);
    game.orbit = 0;
    game.start();
    fprintf(stderr, "%d / %d pixels showed the near wall across 72 views and alternating draw order.\n",
            n - failures, n);
    return failures ? 9 : 0;
}
// Reproduce the 3.5 cm gap between the old window cards and their backing
// planes, then exercise the complete render path with a moving camera.
int cityTest(bool sweep) {
    int oldErrors = 0;
    for (int i = 0; i < 720; ++i) {
        V f = v3(dir(i * kPi / 360.f));
        V side = simd_cross(up, f);
        M projection = viewed(V{}, side, up, f, true);
        for (float d : {2.f, 12.f, 80.f, 240.f, 420.f, 600.f, 760.f}) {
            V at = f * d + side * (d * .17f) + up * .83f;
            auto project = [&](V p) {
                F h = simd_mul(projection, F{p.x, p.y, p.z, 1});
                return h.z / h.w;
            };
            if (project(at) <= project(at + f * .035f))
                return 5;
            oldErrors += (d - .069f) / d == (d + .035f - .069f) / (d + .035f);
        }
    }
    fprintf(stderr, "Depth at 720 angles x 7 distances OK. Previous projection tied %d pairs.\n", oldErrors);
    game.quality = 3;
    game.car = 11;
    game.track = City;
    game.mode = 0;
    game.line = 2;
    game.traffic = 3;
    game.start();
    engine.setup(game, MTLCreateSystemDefaultDevice(), shader());
    if (sweep)
        if (int status = wallReadback())
            return status;
    auto target = engine.texture(2560, 1440, true);
    for (int i = 0; i < (sweep ? 480 : 11); i++)
        @autoreleasepool {
            float d = 92.f;
            if (sweep) {
                game.quality = (i / 120 + 3) % 4;
                d += i * .39f;
                game.orbit = i * (2 * kPi / 120);
                game.cockpit = false;
            } else {
                if (i >= 5) {
                    game.track = (int[]){Freeway, Coast, Highlands, Outback, Downs, City}[i - 5];
                    game.car = (int[]){0, 13, 15, 3, 16, 10}[i - 5];
                    game.start();
                    d = i == 5 ? 154 : i == 10 ? 227 : 27;
                }
                game.orbit = (float[]){0, .49, -.81, 1.52, 3.12, 0, -.19, .15, .17, -.23, -.3}[i];
                game.bots.clear();
                for (int j = 0; j < 6; j++) {
                    float speed = j % 2 ? -12 : 14;
                    AutoCar b = {{},
                                 0,
                                 speed,
                                 d + (i == 1 || i == 2 ? 4.2f : 9.f) + j * 10,
                                 (j % 2 ? 1.f : -1.f) * game.route().laneCenter(),
                                 game.track,
                                 3 + (j + i) % 6};
                    game.locate(b);
                    game.bots.push_back(b);
                }
            }
            game.spawn(d, game.track == City ? -.86f : -game.route().laneCenter());
            game.speed = 19;
            game.gear = 2;
            game.rpm = 4750;
            game.time = i / 60.f;
            auto cb = engine.draw(game, target);
            [cb waitUntilCompleted];
            if (cb.error) {
                NSLog(@"%@", cb.error);
                return 6;
            }
            if (!sweep)
                snap(target, [NSString stringWithFormat:@"bay%d.png", i]);
            if (sweep) {
                uint32_t stripe[2560];
                [target getBytes:stripe
                     bytesPerRow:sizeof(stripe)
                      fromRegion:MTLRegionMake2D(0, 525, 2560, 1)
                     mipmapLevel:0];
                if (adjacent_find(begin(stripe), end(stripe), not_equal_to<uint32_t>()) == end(stripe))
                    return 7;
            }
        }
    if (sweep)
        fprintf(stderr, "480 frames across four quality levels and four complete camera rotations. All Metal "
                        "commands finished.\n");
    return 0;
}
