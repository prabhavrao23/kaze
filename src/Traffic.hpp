#pragma once
C commuterColor(int seed, int body) {
    constexpr int colors[] = {0xf1eee4, 0x272f37, 0x737e87, 0x8e1b1e, 0xd1d7d6, 0x234567, 0x34483c,
                              0xb6ac98, 0x646367, 0x345a76, 0xfafafa, 0xb04728, 0x45505d, 0x212125,
                              0xb3bfca, 0xbdb9b8, 0x274144, 0xdad3c1, 0x9e2835};
    return rgb(colors[(seed * 7 + body * 3 + seed / 6) % size(colors)]);
}
void wheelTags(Mesh &m, size_t first) {
    // -2 and -3 are object-local tags consumed before material assignment.
    for (size_t i = first; i < m.verts.size(); ++i)
        m.verts[i].normal.w = m.verts[i].p.z > 0 ? -2 : -3;
}
void trafficVehicle(Mesh &m, int index) {
    int shared = commuterModels[index];
    if (shared >= 0) {
        Coachwork c(shared);
        previewMesh = true;
        c.shell(m);
        c.cabin(m);
        c.fascia(m);
        size_t mark = m.verts.size();
        c.wheels(m, 0, 0);
        wheelTags(m, mark);
        previewMesh = false;
        return;
    }
    bool jeep = index == 1, hatch = index == 3;
    auto [l, w, roof, h, ax, r, rake, hood] = trafficShapes[index / 2];
    float rear = -l + .11f, topBack = rear + rake, topFront = jeep ? .48f : .237f;
    float cap = jeep ? .863f : hatch ? .768f : .788f;
    C body = rgb(0xb9c1c3), glassTint = rgb(0x1e2932), tail = rgb(0xd93222), steel = rgb(0x757b7f);
    float sill = jeep ? .25f : .166f;
    auto beam = [&](float z) {
        return w * (.98f - .083f * powf(fabsf(z / l), 7.f) + .039f * bell((fabsf(z) - ax) / .452f));
    };
    auto lid = [&](float z) {
        return h - .105f * smooth((z - .2f) / l) - .108f * smooth((z - l + .3f) / .3f);
    };
    auto arch = [&](float z) {
        float a = fabsf(z) - ax;
        return max(sill, r + sqrtf(max(.0f, (r + .048f) * (r + .048f) - a * a)) -
                             .214f * smooth((fabsf(a) - r - .032f) / .041f));
    };
    auto waist = [&](float s, float z, float t) {
        return v(s * beam(z) * (.963f + .039f * sinf(t * kPi) + .016f * t), mixf(arch(z), lid(z) - .066f, t),
                 z);
    };
    for (float s : {-1.f, 1.f}) {
        surface(m, 66, 5, body, 3, [&](float u, float a) { return waist(s, mixf(-l, l, u), a); });
        surface(m, 48, 6, body, 3, [&](float u, float a) {
            float z = mixf(-l, l, u);
            return v(s * beam(z) * .979f * cosf(a * 1.571f), lid(z) - .066f + .113f * sinf(a * 1.571f), z);
        });
        for (float end : {-1.f, 1.f}) {
            V hub = v(s * (w + .012), r, end * ax);
            auto curve = [&](float a) {
                a = a * 3.59f - .227f;
                return hub + (up * sinf(a) + Z * cosf(a)) * (r + .051f);
            };
            piping(m, 18, jeep ? .055 : .031, jeep ? rubber : body, jeep ? 13 : 3, curve);
            m.rod(hub - X * s * .319f, hub - X * s * .016f, r + .04, black, 13, 20);
        }
        m.box(v(s * (w - .012), sill + .028, 0), v(.093, .113, 2 * (ax - r)), carbon, 13);
        auto sideWindow = [&](float x, float t) {
            float z = mixf(mixf(rear, hood, x), mixf(topBack, topFront, x), t);
            return v(s * w * mixf(.937f, cap, t) + s * .019f * sinf(kPi * t), mixf(h + .012f, roof - .04f, t),
                     z);
        };
        surface(m, 8, 6, glassTint, 4, sideWindow);
        for (float x : {.0f, .278f, .6f, 1.f}) {
            bool pillar = x == 0 || x == 1;
            piping(m, 5, pillar ? .064 : .041, pillar ? body : black, pillar ? 3 : 13,
                   [&](float t) { return sideWindow(x, t); });
        }
        for (float y : {0.f, 1.f})
            piping(m, 8, y ? .048f : .016f, y ? body : steel, y ? 3 : 5,
                   [&](float x) { return sideWindow(x, y); });
        for (float t : {.278f, .6f, .962f}) {
            float z = sideWindow(t, 0).z;
            piping(m, 9, .0055, carbon, 13, [&](float b) { return waist(s, z, b) + X * s * .004f; });
            if (t < .95)
                m.box(v(beam(z + .155f) * s, h - .136, z + .155f), v(.043, .038, .178), steel, 5);
        }
        m.rod(sideWindow(.935, .045), v(s * (w + .097), h + .109, .8), .037, carbon);
        m.blob(v(s * (w + .133), h + .14, .8), v(.13, .069, .085), body, 3, 10, 6);
        m.blob(v(s * (w + .133), h + .14, .759), v(.118, .057, .059), steel, 5, 10, 5);
        if (!hatch) {
            float x = s * w * cap * .895f;
            m.rod(v(x, roof + .064, topBack + .074), v(x, roof + .064, topFront - .1), .031, steel, 5);
            for (float z : {topBack + .09f, topFront - .12f})
                m.rod(v(x, roof - .037, z), v(x, roof + .063, z), .035, carbon);
        }
    }
    surface(m, 13, 6, body, 3, [&](float a, float t) {
        float x = 2 * a - 1;
        return v(w * x * cap, roof + .039f - .065f * x * x + .019f * sinf(kPi * t),
                 mixf(topBack - .065, topFront + .043, t));
    });
    for (float end : {-1.f, 1.f}) {
        bool front = end > 0;
        float z = end * l, upper = lid(z), foot = front ? hood : rear, top = front ? topFront : topBack;
        auto glassAt = [&](float a, float t) {
            float x = 2 * a - 1;
            return v(x * w * mixf(.937f, cap, t), mixf(h, roof - .013, t),
                     mixf(foot, top, t) + end * (front ? .125f : .064f) * (1 - x * x) * (1 - t * .81f));
        };
        surface(m, 14, 7, glassTint, 4, glassAt);
        for (float y : {0.f, 1.f})
            piping(m, 12, .029, y ? body : rubber, y ? 3 : 13, [&](float a) { return glassAt(a, y); });
        if (!front) {
            m.box(v(0, roof - .013, topBack - .096), v(w * cap * 2 + .07, .076, .232), body, 3);
            m.box(v(0, roof - .016, topBack - .217), v(.423, .029, .023), tail, 16);
            m.rod(glassAt(.47, .105) - Z * .032, glassAt(.78, .16) - Z * .032, .016, rubber);
        }
        // Close both ends with a curved shoulder, then mount the light buckets.
        surface(m, 14, 8, body, 3, [&](float a, float t) {
            float x = 2 * a - 1;
            return v(w * x * (.874f + .044f * sinf(kPi * t)), mixf(sill, upper + .048f - .046f * x * x, t),
                     z + end * (.039f * (1 - x * x) + .017f * sinf(kPi * t)));
        });
        m.box(v(0, sill + .077, z - end * .009), v(w * 1.814, .158, .15), carbon, 13);
        m.box(v(0, sill + .164, z + end * .043), v(w * 1.63, .03, .067), steel, 5);
        float lampY = upper - .135f;
        if (front) {
            m.box(v(0, lampY - .012, z + .059), v(.985, .225, .054), black, 15);
            for (int i = -2; i <= 2; ++i)
                m.box(v(0, lampY + i * .043, z + .092), v(.915, .009, .02), steel, 5);
            m.box(v(0, sill + .099, z + .073), v(.92, .153, .033), black, 15);
        }
        for (float s : {-1.f, 1.f}) {
            float x = .656 * w * s;
            m.box(v(x, lampY, z + .044 * end), v(.447, .168, .11), front ? carbon : rgb(0x590f13), 13);
            if (!front) {
                for (int n = 0; n < 2; n++)
                    m.box(v(x, lampY + .044 - .059 * n, z - .105), v(.394, .031, .014), tail, 16);
                m.box(v(x + s * .164, lampY, z - .112), v(.047, .136, .018), tail, 16);
                m.box(v(x, sill + .092, z - .092), v(.19, .031, .022), rgb(0xa42b1f), 16);
                V pipe = v(.573 * s, sill + .004, z - .092);
                m.rod(pipe + Z * .123, pipe, .051, chrome, 5, 14);
                m.rod(pipe, pipe - Z * .004, .041, black, 13, 14);
            } else {
                for (float a : {-.073f, .073f}) {
                    V b = v(x + a, lampY, z + .104);
                    m.rod(b, b + Z * .016, .057, chrome, 5, 12);
                    m.rod(b + Z * .016, b + Z * .021, .036, rgb(0xb8d3e0), 9, 10);
                }
                m.box(v(x, lampY + .063, z + .106), v(.418, .021, .024), rgb(0xf9f7ef), 6);
            }
        }
        float y = sill + .275f;
        V placard = v(0, y, z + end * .112);
        m.box(placard, v(.47, .197, .04), carbon, 13);
        auto point = [&](float u, float t) {
            m.vert(placard + v((.5f - u) * end * .434, (.5 - t) * .159, end * .023), Z * end, v(u, t, 0), 18);
        };
        point(0, 0);
        point(0, 1);
        point(1, 1);
        point(1, 1);
        point(1, 0);
        point(0, 0);
        m.rod(v(0, lampY, z + end * .093), v(0, lampY, z + end * .118), .057, chrome, 5, 6);
    }
    if (jeep) {
        V bag = v(0, 1.061, -l - .07);
        m.rod(bag + Z * .23, bag - Z * .21, .384, rubber, 7, 28);
        m.rod(bag - Z * .21, bag - Z * .224, .333, body, 3, 28);
        m.rod(bag - Z * .224, bag - Z * .232, .283, black, 13, 28);
        m.rod(bag - Z * .232, bag - Z * .238, .08, steel, 5, 6);
    }
    m.box(v(0, sill + .09, 0), v(w * 1.69, .14, 2 * l - .07), rubber);
    size_t mark = m.verts.size();
    for (float s : {-1.f, 1.f})
        for (float end : {-1.f, 1.f}) {
            V hub = v(s * (w + .008), r, end * ax);
            m.frame(hub, X * s, up, Z);
            m.rod(-X * .233, X * .017, r, rubber, 7, 24, r * .955);
            m.rod(X * .017, X * .028, r * .741, steel, 5, 24);
            m.rod(X * .028, X * .032, r * .693, black, 13, 24);
            m.rod(X * .032, X * .038, r * .51, rgb(0x37393b), 5, 18);
            for (int i = 0; i < 7; i++) {
                float a = i * 2 * kPi / 7.f;
                m.rod(X * .059, X * .041 + (Z * cosf(a) + up * sinf(a)) * r * .711, .033, silver, 5, 5, .021);
            }
            m.rod(X * .055, X * .069, r * .175, steel, 5, 10);
        }
    wheelTags(m, mark);
    m.frame();
}
