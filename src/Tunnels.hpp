// Sweep the concrete vault, shoulders, light banks and portal surrounds
// over the exact same road samples used for collision and the audio zone.
void tunnelSegment(Mesh &m, const Road &r, int i, int k, const Tunnel &bore) {
    float w = r.w + .55f;
    auto point = [&](int sample, float x, float y) {
        return ground(r.pts[sample] + side(r.tan[sample]) * x, y + .035f * bore.road);
    };
    auto strip = [&](float x, float h, float y, float z, int color, int material = 29) {
        m.quad(point(i, x, h), point(k, x, h), point(k, y, z), point(i, y, z), rgb(color), material);
    };
    bool entrance = i * r.step - r.step < bore.start, exit = k * r.step >= bore.end;
    for (float s : {-1.f, 1.f}) {
        strip(s * w, -.6f, s * w, 4.12f, 0x99a0a2);
        strip(s * w, 4.12f, s * (w - 1.8f), 6.35f, 0x757c81);
        strip(s * (w - 1.8f), 6.35f, 0, 6.65f, 0x555961);
        strip(s * (w - .038f), .11f, s * (w - .038f), .72f, 0x4a4d53);
        strip(s * (w - .049f), .78f, s * (w - .049f), 1.06f, bore.accent, 0);
        strip(s * (w - .063f), 1.12f, s * (w - .063f), 1.18f, 0xece2bf, 6);
        strip(s * (w - .04f), 2.72f, s * (w - .04f), 2.84f, 0x363f46);
        strip(s * (w - 1.8f), 6.29f, s * (w - 2.5f), 6.32f, 0x252933);
        strip(s * (w + .12f), -.5f, s * (w + .12f), 7.48f, 0x767268);
        strip(s * (w + .12f), 7.48f, 0, 7.48f, 0x50523b, 2);
        // Soil and foliage over the cut-and-cover section. At the ends
        // the fill flares out into two shoulders above the concrete.
        auto bank = [&](int j, int step) {
            float d = j * r.step;
            float t = smooth(min(d - bore.start, bore.end - d) / 43.f);
            float wave = sinf(.051f * d + s * 1.3f);
            float xs[] = {0, w * .86f, w + 1.84f, w + 6.f + t * 6.f, w + 18 + 4 * wave};
            float h[] = {7.55f + (6.7f + 2.9f * wave) * t, 7.52f + (5.4f + wave * 2) * t, 7.46f + 3.1f * t,
                         4.26f + t * 1.72f, -.91f};
            return point(j, xs[step] * s, h[step]);
        };
        for (int slice = 0; slice < 4; slice++) {
            m.quad(bank(i, slice), bank(k, slice), bank(k, slice + 1), bank(i, slice + 1), rgb(0x759244), 2);
            if ((entrance || exit) && slice >= 2) {
                int j = entrance ? i : k;
                V a = bank(j, slice), b = bank(j, slice + 1);
                m.quad(a, b, ground(xz(b), -1), ground(xz(a), -1), rgb(0x827769), 10);
            }
        }
        if (i % 3 == 1) {
            V a = bank(i, i % 2 ? 2 : 3);
            float h = 8.3f + 3.1f * cosf(i * .377f + s);
            plant(a - up * .43f, bore.road == Highlands ? 1 : i % 2 ? 2 : 0, h * .95f, h, .89f, i * 1.825f);
        }
        if (i % 3 == 0) {
            V lamp = point(i, s * (w - 2.13f), 6.19f);
            V along = v3(r.tan[i]);
            m.rod(lamp - along * 1.35f, lamp + along * 1.35f, .115, rgb(0xffedc5), 6, 6);
            m.rod(point(i, s * (w - .11f), .42f), point(i, s * (w - .11f), .64f), .089, rgb(0xff9940), 6);
        }
        if (i % 5 == 0) {
            for (auto ab : {pair{point(i, s * w, 0), point(i, s * w, 4.12f)},
                            pair{point(i, s * w, 4.12f), point(i, s * (w - 1.8f), 6.35f)},
                            pair{point(i, s * (w - 1.8f), 6.35f), point(i, 0, 6.65f)}})
                m.rod(ab.first, ab.second, .13f, rgb(0x494c50), 0, 6);
        }
        if (entrance || exit) {
            int j = entrance ? i : k;
            auto at = [&](float x, float y) { return point(j, x * s, y); };
            C rock = rgb(0xaaa699);
            m.quad(at(w, -.5), at(w, 4.12), at(w + 2, 7.5), at(w + 2, -.5), rock, 29);
            m.quad(at(w, 4.12), at(w - 1.8, 6.35), at(w - 1.8, 7.5), at(w + 2, 7.5), rock, 29);
            m.quad(at(w - 1.8, 6.35), at(0, 6.65), at(0, 7.5), at(w - 1.8, 7.5), rock, 29);
            m.rod(at(w, .15), at(w, 4.12), .18, rgb(0xd6c79d), 5);
            m.rod(at(w, 4.12), at(w - 1.8, 6.35), .18, rgb(0xd6c79d), 5);
            m.rod(at(w - 1.8, 6.35), at(0, 6.65), .18, rgb(0xd6c79d), 5);
            V light = at(w * .45f, 6.07f);
            m.rod(light, light + up * .52, .061, rgb(0x202a31));
            for (float a : {-1.f, 1.f})
                m.rod(light, light + v3(side(r.tan[j])) * a * .274f + up * .236f, .067, rgb(0x28ffb4), 6);
        }
    }
}
