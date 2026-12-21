#pragma once
// Reconstruct a height field from the measured north loop profile. Interpolate
// out into the verge so recovery, banking cues and the road mesh agree.
struct EifelHeight {
    static constexpr int W = 820, H = 704;
    float grid[W * H] = {};
    EifelHeight() {
        vector<float> mass(W * H);
        vector<float> profile(begin(ringAltitude), end(ringAltitude));
        // The recorded trace has a few very short height spikes. Smooth the
        // longitudinal profile before spreading it laterally into the hills.
        for (int pass = 0; pass < 6; pass++) {
            auto prev = profile;
            int n = int(profile.size());
            for (int i = 0; i < n; i++) {
                profile[i] = (prev[(i + n - 2) % n] + prev[(i + n - 1) % n] * 2 + prev[i] * 3 +
                              prev[(i + 1) % n] * 2 + prev[(i + 2) % n]) /
                             9;
            }
        }
        for (int pass = 0; pass < 24; pass++)
            for (int i = 0; i < size(course9); i++) {
                int j = (i + 1) % size(course9);
                float rise = profile[j] - profile[i], limit = simd_distance(course9[j], course9[i]) * .158f;
                float correction = .5f * (rise - clamp(rise, -limit, limit));
                profile[j] -= correction;
                profile[i] += correction;
            }
        for (int i = 0; i < size(course9); i++) {
            P point = course9[i] * 1.003708f / 10.f + P{410, 380};
            for (int y = -20; y <= 20; y++)
                for (int x = -20; x <= 20; x++) {
                    int u = int(point.x) + x, v = int(point.y) + y;
                    float dd = (point.x - u) * (point.x - u) + (point.y - v) * (point.y - v);
                    float k = 1.f / (1 + dd * .113f);
                    float weight = k * k * k;
                    if (u < 0 || u >= W || v < 0 || v >= H)
                        continue;
                    grid[u + W * v] += profile[i] * weight;
                    mass[u + W * v] += weight;
                }
        }
        for (int i = 0; i < W * H; i++) {
            float weight = mass[i];
            if (weight > 0)
                grid[i] /= weight;
            float hills = 175 + 80 * sinf((i % W) * .013f) * cosf((i / W) * .024f);
            grid[i] = mixf(hills, grid[i], smooth(weight * 3600));
        }
        // Spread nearby contours into the hills and filter GPS jitter.
        // Narrow at the centreline, progressively wider away from the road.
        vector<float> buf(W * H);
        for (int step : {10, 8, 6, 5, 4, 3, 2, 2, 1, 1}) {
            for (int y = step; y < H - step; y++)
                for (int x = step; x < W - step; x++) {
                    int i = x + W * y;
                    float blend = step <= 1 ? .54f : .91f * (1 - smooth(mass[i] * step * 3));
                    float mean =
                        (grid[i + step] + grid[i - step] + grid[i + W * step] + grid[i - W * step]) * .25f;
                    buf[i] = mixf(grid[i], mean, blend);
                }
            for (int y = step; y < H - step; y++)
                copy_n(&buf[y * W + step], W - 2 * step, grid + y * W + step);
        }
    }
    float get(P local) const {
        P p = local * .1f + P{410, 380};
        float x = clamp(p.x, 0.f, W - 1.001f), y = clamp(p.y, 0.f, H - 1.001f);
        int index = int(x) + int(y) * W;
        float tx = x - int(x);
        return mixf(mixf(grid[index], grid[index + 1], tx), mixf(grid[index + W], grid[index + W + 1], tx),
                    y - int(y));
    }
};
float venueHeight(P p) {
    if (p.y > 8500 && p.x < -8850) {
        static const EifelHeight eifel;
        return eifel.get(p - venueCenter(9));
    }
    int i = clamp(int(roundf((p.y + 5400.f) / 3600.f)), 0, 4) * 2 + (p.x < -8300);
    P q = p - venueCenter(i);
    float x = q.x, z = q.y;
    if (i == 1)
        return 76 + 46 * sinf((z - 60) * .0025f) + 7 * sinf(.004f * x + .003f * z);
    return 42 + circuits[i].relief * (.72f * sinf(.0051f * x + .0013f * z) + .58f * cosf(.0061f * z) +
                                      .13f * sinf(.0081f * x + .009f * z));
}
