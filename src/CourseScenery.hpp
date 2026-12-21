// Included inside Scenery. Build only the current track and its surroundings.
void buildCircuit(World &world, int track) {
    const int id = track - RouteCount;
    const Road &r = world.roads[track];
    origin = venueCenter(id);
    const auto &venue = circuits[id];
    const float w = r.w;
    const bool eifel = id == 9, wooded = eifel || id == 1 || id == 2 || id == 4;
    const C kerb = rgb(venue.kerb), white = rgb(0xf5f3e8), metal = rgb(0x909da2), dark = rgb(0x202935);
    // Keep the terrain mesh local to the parts of the hillside seen from the course.
    constexpr int grid = 520, tile = 16;
    vector<bool> marked(grid * grid);
    for (int i = 0; i < r.count(); i += 12) {
        P mid = (r.pts[i] - origin) / tile + grid / 2;
        for (int z = max(0, int(mid.y) - 34); z <= min(grid - 1, int(mid.y) + 34); z++)
            for (int x = max(0, int(mid.x) - 34); x <= min(grid - 1, int(mid.x) + 34); x++)
                marked[x + grid * z] = true;
    }
    for (int z = 0; z < grid; z++)
        for (int x = 0; x < grid; x++)
            if (marked[x + z * grid]) {
                P a = origin + (P{float(x), float(z)} - grid / 2) * tile;
                P dx = {tile, 0}, dz = {0, tile};
                auto h = [](P q) { return ground(q, -1.18); };
                bin(a).quad(h(a), h(a + dz), h(a + dz + dx), h(a + dx), rgb(0x597440), 2);
            }
    auto at = [&](float d, float x, float h) { return ground(r.at(d) + side(r.forward(d)) * x, h); };
    auto crosses = [&](P p, float dist) { return world.nearPoint(p, track).dist < dist; };
    // Position braking boards from measured curvature peaks, with a clear run-in.
    float last = -1000;
    for (int i = 0; i < r.count(); i++) {
        float d = i * r.step;
        if (fabsf(r.curve[i]) < .0105f || d - last < 260 || r.speed(d - 120) < 47)
            continue;
        last = d;
        float outer = r.curve[i] > 0 ? -1 : 1;
        for (int n : {50, 100, 150}) {
            float a = d - n;
            P f = r.forward(a), x = side(f);
            V b = at(a, outer * (w + 3.95), .01);
            auto &m = bin(xz(b));
            m.frame(b, v3(x), up, v3(f));
            m.box(v(0, .53, 0), v(.095, 1.2, .1), metal);
            m.box(v(0, 1.24, 0), v(1.98, 1.04, .1), white);
            float start = n == 50 ? -.3f : -.6f;
            for (char digit : to_string(n)) {
                int mask = digit == '1' ? 6 : digit == '0' ? 63 : 109;
                for (int j = 0; j < 7; j++)
                    if (mask & (1 << j)) {
                        const float dx[] = {0, .192, .192, 0, -.192, -.192, 0},
                                    dy[] = {.356, .178, -.178, -.356, -.178, .178, 0};
                        m.box(v(start + dx[j], 1.24 + dy[j], -.055),
                              j % 3 ? v(.087, .373, .009) : v(.44, .084, .009), dark);
                    }
                start += .6f;
            }
            m.frame();
        }
    }
    for (int i = 0; i < r.count(); i++) {
        int k = r.ix(i + 1);
        P p = r.pts[i], f = r.tan[i], s = side(f);
        Mesh &m = bin(p);
        float d = i * r.step;
        auto point = [&](int j, float x, float h) { return ground(r.pts[j] + side(r.tan[j]) * x, h); };
        auto strip = [&](float x, float y, float a, float b, C c, int mat = 0) {
            m.quad(point(i, x, a), point(k, x, a), point(k, y, b), point(i, y, b), c, mat);
        };
        auto vertex = [&](int j, float x, float meters) {
            V a = point(j, x, .078);
            V tx = point(j, x + .4f, .078) - a;
            V tz = ground(xz(a) + r.tan[j] * .4f, .078) - a;
            m.vert(a, unit(simd_cross(tz, tx)), v(x - r.line[j], meters, w), 25);
        };
        for (int j = 0; j < 6; j++) {
            float a = w * (j / 3.f - 1), b = a + w / 3, l = r.step * (i % 32);
            vertex(i, a, l);
            vertex(k, a, l + r.step);
            vertex(k, b, l + r.step);
            vertex(k, b, l + r.step);
            vertex(i, b, l);
            vertex(i, a, l);
        }
        bool nearGrid = d < 172 || r.length - d < 92;
        bool bend = fabsf(r.curve[i]) > .0038 || fabsf(r.curve[r.ix(i + 5)]) > .005 ||
                    fabsf(r.curve[r.ix(i - 5)]) > .005;
        for (float sign : {-1.f, 1.f}) {
            float edge = w * sign;
            strip(edge - sign * .21f, edge - sign * .025f, .112, .112, white, 12);
            C paint = (i % 2 ? white : kerb);
            if (bend) {
                strip(edge, edge + sign * .24, .082, .157, paint, 12);
                strip(edge + sign * .24, edge + sign * .91, .157, .083, paint, 12);
                strip(edge + sign * .91, edge + sign * 1.4, .05, .02, rgb(eifel ? 0x486044 : 0x238d73), 12);
            } else
                strip(edge, edge + sign * .45, .066, .01, rgb(0xabaa98), 10);
            for (int b = 0; b < 4; b++) {
                float a = b * 3.f;
                int mat = (bend && !eifel && sign * r.curve[i] < 0 && b < 2) ? 10 : 2;
                strip(edge + sign * a, edge + sign * (a + 3), b == 0 ? .008f : -.024f,
                      b == 3 ? -1.45f : -.024f, rgb(0xcabc9f), mat);
            }
            // Corrugated crash barrier, painted wall in the pits, and high catch fence.
            float x = edge + sign * 6.27f;
            bool wall = nearGrid || (!eifel && bend);
            V base = point(i, x, .0), end = point(k, x, .0);
            if (wall) {
                strip(x, x, -.15, .98, (i / 3) % 2 ? white : kerb, 10);
                strip(x, x + sign * .32, .98, .98, metal);
            } else {
                strip(x, x, .16, .89, metal, 26);
                strip(x, x + sign * .16, .89, .89, metal);
                if (i % 2 == 0)
                    m.box(base + up * .33, v(.121, 1.19, .125), dark);
            }
            if (nearGrid || !eifel || sign * r.curve[i] < -.0025f || i % 89 < 45) {
                if (i % 2 == 0) {
                    V tip = base + up * 3.24;
                    m.rod(base, tip, .056, dark, 0, 4);
                    m.rod(tip, tip - v3(s) * sign * .43 + up * .53, .039, dark, 0, 4);
                }
                for (float h : {1.76f, 3.24f, 3.77f}) {
                    V shift = up * h - (h > 3.5 ? v3(s) * sign * .43f : V{});
                    m.quad(base + shift, end + shift, end + shift + up * .026, base + shift + up * .026,
                           dark);
                }
            }
            if (i % 25 == 0)
                m.box(base + up * 1.03, v(.133, .27, .132), sign < 0 ? white : rgb(0xff5531), 6);
            // Dense grass follows the verge without covering kerbs or run-off.
            for (int tuft = 0; tuft < (eifel ? 7 : 4); tuft++) {
                float lateral = randf(bend ? 1.6 : .65, 6.04);
                if (bend && sign * r.curve[i] < 0 && !eifel)
                    continue;
                P q = p + s * (edge + sign * lateral) + f * randf(0, r.step);
                float h = randf(.14, .46) * (.94 + .25 * cosf(.108 * d));
                plant(ground(q, -.08), tuft % 3 == 0 ? 7 : 4, randf(.96, 2.89), h, randf(.78, 1.23),
                      heading(f) + randf(-.95, .95));
            }
            if (nearGrid)
                continue;
            float density = wooded ? 1.f : id == 7 ? .16f : .44f + .31f * sinf(d * .006);
            if (randf() < density) {
                P q = p + s * (edge + sign * randf(6.87, 10.4));
                if (!crosses(q, w + 6))
                    plant(ground(q, -.68), 6, randf(3.6, 8), randf(1.8, 4.5), randf(.68, .94),
                          heading(f) + 1.57);
            }
            for (int t = 0; t < (wooded ? 6 : 4); t++) {
                if (randf() > density)
                    continue;
                float off = t == 0 ? randf(9, 17) : randf(18, wooded ? 149 : 85);
                P q = p + s * (edge + sign * off) + f * randf(-4, 4);
                if (crosses(q, w + 7.25))
                    continue;
                float h = randf(8.7, 22) * (id == 7 ? .64f : 1.f);
                int kind = (eifel || id == 1) && randf() > .33
                               ? 1
                               : ((id == 5 || id == 0) && randf() < .17 ? 3 : (i + t) % 2 * 2);
                float width = h * randf(.76, 1.28) * (kind == 1 ? .77f : 1);
                plant(ground(q, -1.32), kind, width, h, randf(.67, 1.06), randf(0, 6.28));
                if (off < 22)
                    bin(q).rod(ground(q, -1.42), ground(q, h * .42), h * .017, rgb(0x59493b), 10, 5,
                               h * .012);
            }
        }
    }
    // Vary sightlines, colour and spectator structures around each circuit.
    for (int j = 0; j < r.count(); j += 14) {
        P p = r.pts[j], f = r.tan[j], s = side(f);
        float d = j * r.step;
        if (d < 235 || d > r.length - 177)
            continue;
        if (id == 0 || id == 5) {
            // Urban skyline beyond the park fences.
            P q = p + s * randf(93, 237) * (j % 4 ? 1 : -1);
            if (!crosses(q, 53))
                cityBuilding(bin(q), ground(q, -4), P{0, 1}, randf(17, 33), randf(28, 97), j / 14);
        } else if (id == 3 && j % 112 == 0) {
            P q = p + s * (j % 3 ? -114 : 118);
            if (!crosses(q, 60)) {
                Mesh &m = bin(q);
                m.frame(ground(q, -3), v3(s), up, v3(f));
                m.box(v(0, 7, 0), v(37, 14, 67), rgb(0xa6aeb3), 10);
                m.box(v(0, 14, 0), v(39, 1, 69), dark);
                for (float a : {-18.6f, 18.6f})
                    m.box(v(a, 11, 0), v(.3, 2, 66), rgb(0x435465), 4);
                m.frame();
            }
        } else if (id == 7) {
            for (float sign : {-1.f, 1.f}) {
                P q = p + s * (sign * randf(33, 51));
                if (crosses(q, 32))
                    continue;
                bin(q).blob(ground(q, -3), v(18, randf(7, 13), 23), rgb(0xbeb17b), 10, 15, 7);
                if (j % 224 == 0) {
                    P t = q + s * (sign * 122);
                    if (!crosses(t, 62))
                        turbines.push_back(ground(t));
                }
            }
        } else if (eifel || id == 1) {
            if (sinf(d * .037f) < .52f)
                continue;
            for (float a : {-1.f, 1.f}) {
                if (terrain(p + s * a * 35) < terrain(p) + 1.4f)
                    continue;
                P q = p + s * a * 18;
                if (crosses(q, 16))
                    continue;
                auto &m = bin(q);
                m.frame(ground(q, -1.35), v3(s), up, v3(f));
                for (int t = -3; t < 4; t++) {
                    float h = randf(4, 8);
                    m.box(v(.5f * a, h * .5f, t * 4.9), v(2, h, 5.1), rgb(0x626661), 10);
                    for (int slab = 0; slab < 4; slab++)
                        m.box(v(-.58 * a, slab * 1.28, t * 4.9), v(.34, .098, 5.1), dark);
                }
                m.frame();
            }
        }
    }
    // Timing bridges on straights offer a fixed braking reference.
    for (float d = 470; d < r.length - 300; d += eifel ? 3150.f : 1470.f) {
        P f = r.forward(d), s = side(f);
        if (fabsf(r.curve[r.ix(int(d / r.step))]) > .007)
            continue;
        float h = 6.47f;
        auto &m = bin(r.at(d));
        m.frame(at(d, 0, 0), v3(s), up, v3(f));
        for (float sign : {-1.f, 1.f}) {
            m.box(v(sign * (w + 6.9), 2.8, 0), v(.54, 10, .62), metal);
            for (float side : {-1.f, 1.f})
                m.rod(v(sign * (w + 6.9), 3.9, 0), v(sign * (w + 4.3), h, side * .68), .142, metal, 5);
        }
        m.box(v(0, h, 0), v(w * 2 + 14.9, 1.76, 1.9), dark);
        m.box(v(0, h - .91, 0), v(w * 2 + 14.9, .116, 2.1), kerb);
        for (float sign : {-1.f, 1.f})
            for (float n : {0.f, 1.f, 2.f}) {
                float x = sign * (w + .87f * n + 1.24f);
                m.quad(v(x, h - .86, -.961), v(x + .43, h - .86, -.961), v(x + 1.1, h + .86, -.961),
                       v(x + .67, h + .86, -.961), kerb);
            }
        auto vert = [&](float u, float t) {
            m.vert(v((u - .5f) * 14.8f, h + (.5f - t) * 1.48f, -.97f), -Z, v(u, t, id), 28);
        };
        vert(0, 0);
        vert(0, 1);
        vert(1, 1);
        vert(1, 1);
        vert(1, 0);
        vert(0, 0);
        m.frame();
    }
    // Start line, 12 staggered stalls, timing bridge and pit buildings.
    Mesh &m = bin(r.pts[0]);
    for (int j = 0; j < 2; j++)
        for (int block = 0; block < 34; block++) {
            float a = block * w / 17 - w, b = a + w / 17, d = (j - 1) * .36f;
            m.quad(at(d, a, .12), at(d + .36, a, .12), at(d + .36, b, .12), at(d, b, .12),
                   (j + block) % 2 ? white : dark);
        }
    for (int j = 0; j < gridSize; j++) {
        float d = (7 - j) * gridSpacing + 2.65f, x = j % 2 ? -2.08f : 2.08f;
        auto box = [&](float a, float b, float depth) {
            m.quad(at(d, x + a, .114), at(d - depth, x + a, .114), at(d - depth, x + b, .114),
                   at(d, x + b, .114), white, 12);
        };
        box(-1.39, 1.39, .14);
        box(-1.39, -1.26, .94);
        box(1.26, 1.39, .94);
    }
    P forward = r.forward(51);
    m.frame(at(51, 0, 0), v3(side(forward)), up, v3(forward));
    for (float sign : {-1.f, 1.f})
        m.box(v(sign * (w + 4.9), 3.5, 0), v(.56, 8.1, .57), metal);
    m.box(v(0, 6.74, 0), v(2 * w + 11, 1.72, .78), dark);
    m.box(v(0, 5.85, 0), v(2 * w + 11, .13, .91), kerb);
    for (float side : {-1.f, 1.f})
        for (int j = 0; j < 4; j++) {
            float x = side * (w * .84 + j * .87);
            m.quad(v(x, 6.09, -.42), v(x + .38, 6.09, -.42), v(x + .92, 7.36, -.42), v(x + .54, 7.36, -.42),
                   white);
        }
    for (int j = -2; j <= 2; j++)
        for (float y : {6.36f, 7.08f})
            m.rod(v(j * .84, y, -.41), v(j * .84, y, -.51), .245, rgb(0x060708), 13, 12);
    m.frame();
    for (int j = -4; j < 13; j++) {
        float d = j * 11.f;
        P f = r.forward(d), s = side(f);
        for (float sign : {-1.f, 1.f}) {
            V p = at(d, sign * (w + 16), -.25);
            if (crosses(xz(p), w + 13) || crosses(xz(p) + f * 5.5f, w + 12.6) ||
                crosses(xz(p) - f * 5.5f, w + 12.6))
                continue;
            auto &piece = bin(xz(p));
            piece.frame(p, v3(s), up, v3(f));
            // Each bay has an actual recessed face and concrete returns.
            // Five separated crowd tiers avoid the old block spectators.
            auto section = [&](float x0, float x1, float low, float high, float v0, float v1, bool mirror) {
                auto corner = [&](float a, float t) {
                    V at = v(mixf(x0, x1, t), mixf(high, low, t), mixf(-5.45, 5.45, a));
                    piece.vert(at, X * (-sign), v(mirror ? 1 - a : a, mixf(v0, v1, t), sign), 36);
                };
                corner(0, 0);
                corner(1, 0);
                corner(1, 1);
                corner(1, 1);
                corner(0, 1);
                corner(0, 0);
            };
            if (sign > 0) {
                piece.box(v(.76, 3, 0), v(11.28, 7.85, 11.04), rgb(0xacaba8), 10);
                piece.box(v(-.54, 7, 0), v(14, 2.8, 11.08), rgb(0x223042), 4);
                section(-5.03, -5.03, .035, 4.33, .48, .946, j % 2 == 0);
                for (float h : {4.92f, 5.74f, 8.41f})
                    piece.box(v(-1, h, 0), v(15, .23, 11.08), white);
                for (float t : {-5.38f, 0.f, 5.38f}) {
                    piece.box(v(-5.96, 1.88, t), v(2.25, 5.01, .34), rgb(0xb5b5b1), 10);
                    piece.box(v(-7.62, 7, t), v(.12, 2.84, .12), metal);
                }
                for (float t : {-2.68f, 2.68f}) {
                    piece.box(v(-6.52, 4.46, t), v(1.5, .688, 5.315), kerb);
                    piece.box(v(-6.64, 4.089, t), v(.252, .043, 3.428), rgb(0xf4f7fa), 6);
                    for (int layer = 0; layer < 3; layer++) {
                        V stack = v(-6.24, .224 + layer * .228, t + 1.92);
                        piece.rod(stack, stack + up * .215, .322, dark, 7, 14);
                    }
                }
            } else {
                for (int row = 0; row < 9; row++) {
                    float x = 4 - row * 1.1f, base = .6f + row * .74f;
                    piece.box(v(x, base, 0), v(1.2, 1.45, 11.1), row % 2 ? dark : metal);
                    float top = (int[]){376, 281, 188, 94, 2}[(row + j + 5) % 5] / 1024.f;
                    section(x + .18f, x + .526f, base + .689f, base + 1.794f, top, top + .09f, j % 2 == 0);
                    if (row % 3 == 0)
                        piece.box(v(x + .55, base + 1.024, 0), v(.032, .056, 10.94), metal, 5);
                }
                piece.box(v(-5.2, 4.58, 0), v(.34, 11.8, .29), metal);
                piece.rod(v(-5.2, 7, 0), v(4.6, 10, 0), .132, metal);
                for (int u = 0; u < 5; u++)
                    piece.rod(v(-5.8, 10, u * 2.2 - 4.4), v(5.7, 10, u * 2.2 - 4.4), .079, dark);
                piece.box(v(-.33, 10.2, 0), v(12.34, .26, 11.16), white);
                piece.box(v(5.82, 10.13, 0), v(.13, .61, 11.22), kerb);
            }
            piece.frame();
        }
    }
}
