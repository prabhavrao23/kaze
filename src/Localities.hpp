#pragma once

// Geometry shared by the ocean bluffs and the weathered inland outcrops.
void sandstone(Mesh &m, V base, float radius, float height, float seed, bool sea) {
    auto layer = [&](float t, float a) {
        float width =
            1 - .24f * t + .04f * sinf(39 * t + seed) + .085f * cosf(t * 13) + .28f * smooth(1 - 4 * t);
        float fluting =
            1 + .16f * cosf(3 * a + seed) + .064f * sinf(9 * a - 2 * t + seed) + .04f * cosf(19 * a);
        float h = t * height * (.93f + .044f * sinf(a * 4 + seed) + .026f * sinf(a * 9));
        return base + v(cosf(a) * radius * fluting * width + .17f * radius * t, h,
                        sinf(a) * radius * width * .82f * fluting);
    };
    int sides = sea ? 27 : 12;
    V cap = base + up * .989f * height;
    for (int j = 0; j < sides; j++) {
        float a = j * 2 * kPi / sides, b = (j + 1) * 2 * kPi / sides;
        auto color = rgb(sea ? 0xd5a06e : 0xbd6841);
        for (int i = 0; i < 7; i++) {
            float y = i / 7.f;
            V p = layer(y, a), q = layer(y, b), r = layer(y + 1 / 7.f, b), s = layer(y + 1 / 7.f, a);
            m.quad(p, q, r, s, color * (.8f + .17f * y + .08f * cosf(j * 1.29f + seed)), 20);
        }
        m.tri(cap, layer(1, a), layer(1, b), sea ? rgb(0x797844) : rgb(0xa95434), 10);
    }
}
void lighthouse(Mesh &m, V p) {
    C chalk = rgb(0xfff9eb), red = rgb(0xc43324), rail = rgb(0x242728);
    m.rod(p - up * 2, p + up, 3.75f, rgb(0x79766f), 10, 28);
    m.rod(p, p + up * 18, 3.38f, chalk, 0, 32, 1.81f);
    m.rod(p + up * 11, p + up * 14, 2.46f, red, 0, 32, 2.2f);
    m.rod(p + up * 17, p + up * 18.3f, 2, rail, 0, 32, 2.88f);
    m.rod(p + up * 18.3f, p + up * 21.45f, 1.67f, rgb(0x8cb0c0), 4, 24);
    for (int j = 0; j < 18; j++) {
        V a = v3(dir(j * 2 * kPi / 18)), b = v3(dir((j + 1) * 2 * kPi / 18));
        m.rod(p + a * 2.72f + up * 18.2, p + a * 2.72f + up * 19.28, .056f, rail);
        m.rod(p + a * 2.72f + up * 19.28, p + b * 2.72f + up * 19.28, .064f, rail);
        m.rod(p + a * 1.681f + up * 18, p + a * 1.681f + up * 21.58, .079f, rail);
    }
    m.rod(p + up * 21.42f, p + up * 23.61f, 2.38, red, 3, 28, .23);
    m.rod(p + up * 23.55f, p + up * 25.47f, .105, rail);
    for (int i = 0; i < 3; i++)
        m.box(p + v(0, 3 + 4 * i, -3.2 + i * .35), v(.68, 1.4, .12), rail);
}
void cutter(Mesh &m, V p, float k) {
    m.frame(p, X * k, up * k, Z * k);
    m.rod(v(-4, .55, 0), v(4, .55, 0), .84, rgb(0xf4efe4), 0, 8, .38);
    m.rod(v(0, .6, 0), v(0, 12, 0), .064, rgb(0x46444a));
    m.tri(v(.12, 11.89, 0), v(.12, 2, 0), v(4, 2, -.48), rgb(0xfafafa));
    m.tri(v(-.12, 10, 0), v(-.12, 1.7, 0), v(-3.25, 1.6, .35), rgb(0xf67e47));
    m.frame();
}
// A decal on the front face of a locally oriented sign.
void signText(Mesh &m, V middle, float width, float height, int index, bool reverse = false,
              int background = 0) {
    auto vert = [&](float u, float t) {
        V p = middle + v((u - .5f) * width * (reverse ? -1 : 1), (.5f - t) * height, 0);
        m.vert(p, reverse ? Z : -Z, v(u, t, index + background * 12), 24);
    };
    vert(0, 0);
    vert(0, 1);
    vert(1, 1);
    vert(1, 1);
    vert(1, 0);
    vert(0, 0);
}
// Route panels 0..5, regulatory and warning signs 6..13.
// Feed normalized UV directly to both the main and the reflection pass.
void roadFace(Mesh &m, V center, float width, float height, int index, bool diamond = false) {
    auto corner = [&](float u, float t) {
        float x = width * (u - .5f), y = height * (.5f - t);
        if (diamond) {
            float a = x;
            x = .707107f * (a - y);
            y = .707107f * (a + y);
        }
        m.vert(center + v(x, y, 0), -Z, v(u, t, index), 35);
    };
    corner(0, 0);
    corner(0, 1);
    corner(1, 1);
    corner(1, 1);
    corner(1, 0);
    corner(0, 0);
}
void intersectionSign(Mesh &m, P pos, P forward, int road) {
    m.frame(ground(pos), v3(side(forward)), up, v3(forward));
    C steel = rgb(0x838b87);
    for (float a : {-1.f, 1.f}) {
        m.rod(v(a * 1.31, -.61, 0), v(a * 1.31, 3.61, 0), .067, steel, 5, 8);
        m.box(v(0, 3.02 + a * .46, -.042), v(4.74, .065, .08), steel, 5);
    }
    m.box(v(0, 3.02, -.11), v(4.88, 1.56, .075), steel);
    roadFace(m, v(0, 3.02, -.151), 4.87, 1.55, road + 16);
    m.frame();
}
void vergeSign(Mesh &m, V at, P forward, int id) {
    m.frame(at, v3(side(forward)), up, v3(forward));
    bool parking = id == 12, bend = id == 10 || id == 11, diamond = id == 13;
    float level = parking ? 2.52f : 2.19f, size = parking ? .68f : bend || diamond ? 1.13f : 1.04f;
    C steel = rgb(0x8e9690);
    m.rod(v(0, -.62, 0), v(0, level + size * .42, 0), .048, steel, 5, 8);
    if (diamond)
        m.frame(at + up * level, (v3(side(forward)) + up) * .707107f, (up - v3(side(forward))) * .707107f,
                v3(forward));
    float y = diamond ? 0 : level;
    m.box(v(0, y, -.071), v(size + .027, size + .027, .057), steel, 5);
    roadFace(m, v(0, y, -.105), size, size, id);
    m.frame();
}
void farm(Mesh &m, V p, P forward) {
    m.frame(p, v3(side(forward)), up, v3(forward));
    C iron = rgb(0x87918f), siding = rgb(0xa5513a), wood = rgb(0xe3d9bc);
    m.box(v(0, 2.33, 0), v(15, 6.8, 10), siding, 10);
    for (float s : {-1.f, 1.f}) {
        m.tri(v(-7.5, 5.73, 5 * s), v(7.5, 5.73, 5 * s), v(0, 8.86, s * 5), siding, 10);
        m.quad(v(7.94 * s, 5.65, -5.49), v(7.94 * s, 5.65, 5.49), v(0, 8.86, 5.49), v(0, 8.86, -5.49), iron,
               10);
        m.box(v(0, 2.25, 5.08 * s), v(5.56, 5.44, .19), rgb(0x54392e));
        for (float side : {-1.f, 1.f}) {
            m.rod(v(2.72 * side, 4.9, s * 5.21), v(-2.72 * side, 0, s * 5.21), .099, wood, 0, 4);
            m.rod(v(7.94 * side, 5.64, s * 5.5), v(0, 8.88, s * 5.5), .12, wood, 0, 4);
        }
        V center = v(11.4, 0, s * 2.93);
        m.rod(center - up, center + up * 9.85, 2.42, iron, 5, 18);
        m.rod(center + up * 9.85, center + up * 11.29, 2.56, iron, 5, 18, .14);
        for (int i = 0; i < 5; i++)
            m.rod(center + up * float(i * 2), center + up * (i * 2 + .127), 2.46, rgb(0x5e696c), 5, 14);
    }
    m.frame();
}
// Textured wall sections are the exterior itself. There is no nearly
// coincident shell to shine through at a distance. +Z faces the street.
void cityBuilding(Mesh &m, V p, P f, float width, float height, int variant) {
    m.frame(p, v3(side(f)), up, v3(f));
    bool retail = width < 15;
    float w = width * .5f, depth = width * .49f;
    int style = (variant * 7 + variant / 5) % 4, key = (variant * 5 + variant / 7) % 6;
    int floors = max(2, int(roundf(height / 3.22f)));
    float story = retail ? 3.45f : 3.27f;
    height = story * floors;
    C rim = rgb((int[]){0x899498, 0x694f44, 0xd7c8b4, 0x494a4b}[style]);
    C metal = rgb(0x343b3d), stone = rgb(0x999287);
    auto sheet = [&](V n, V right, float d, float half, float low, float high, int mat, int idx,
                     float repeats, float stacks) {
        auto pt = [&](float u, float y) {
            m.vert(n * d + right * (half - 2 * half * u) + up * mixf(high, low, y), n,
                   v(repeats * u, stacks * y, idx), mat);
        };
        pt(0, 0);
        pt(1, 0);
        pt(1, 1);
        pt(1, 1);
        pt(0, 1);
        pt(0, 0);
    };
    m.box(v(0, -.87, 0), v(width, 2.22, depth * 2), stone, 10);
    for (int face = 0; face < 4; ++face) {
        V n = v3(dir(face * kPi * .5f)), right = v3(side(dir(face * kPi * .5f)));
        float d = face % 2 ? w : depth, r = face % 2 ? depth : w;
        bool shop = retail && face == 0;
        float low = shop ? story : .23f;
        int rows = floors - (shop ? 1 : 0);
        sheet(n, right, d, r, low, height, 21, style + 4 * (variant % 5), roundf(2 * r / 12.f), rows / 4.f);
        if (shop) {
            int storefront = (int[]){1, 0, 2, 0, 2, 3}[key];
            sheet(n, right, d, r, .235, story, 33, storefront, 1, 1);
        }
    }
    for (float a : {-1.f, 1.f})
        for (float b : {-1.f, 1.f})
            m.box(v(a * w, height / 2, b * depth), v(.222, height, .222), rim, 10);
    m.box(v(0, height - .056, 0), v(width + .44, .33, depth * 2 + .44), rim, 10);
    m.box(v(-.7, height + .72, 0), v(width * .48, 1.49, depth * 1.05), rgb(0x8b8985), 10);
    if (!retail) {
        // Vertical fins and plant rooms break up the silhouette of the towers.
        if (variant % 3 == 0) {
            m.box(v(w * .54, height + 1.84, .5), v(width * .29, 4.2, depth * .93), rim, 10);
            m.rod(v(.2, height, .28), v(.2, height + 6 + (variant % 11), .28), .109, metal, 0, 5, .035);
        }
        for (int i = 2; i < floors; i += 4)
            m.box(v(0, story * i, 0), v(width + .62, .24, depth * 2 + .62), rim, 10);
        for (float a : {-1.f, 1.f})
            m.box(v(w * .89 * a, height * .5, depth + .13), v(.36, height, .57), rim, 10);
    } else {
        // Separate sun shades, mullions, fascias and soffits with underside lighting.
        int tone = (key * 2 + variant / 9) % 5 + 1;
        C accent = rgb((int[]){0x205958, 0xa8492b, 0xb58a41, 0x273949, 0x873f34}[tone - 1]);
        float reach = 1.3f + .36f * (variant % 4);
        m.box(v(0, 3.29, depth + reach * .5), v(width + .12, .23, reach + .036), metal);
        m.box(v(0, 3.32, depth + reach), v(width + .11, .55, .135), accent);
        signText(m, v(0, 3.32, depth + reach + .072), 4.53, .487, 6 + key, true, tone);
        for (float a : {-1.f, 1.f}) {
            m.box(v(a * (w - .2f), 1.74, depth + .1), v(.38, 3.5, .48), rim, 10);
            m.box(v(a * w * .2, 1.64, depth + .042), v(.074, 3, .108), metal, 5);
            m.box(v(a * w * .59, 3.159, depth + reach * .63), v(1.88, .038, .11), rgb(0xffddb4), 9);
            if (variant % 3)
                m.rod(v(a * (w - .29), .2, depth + reach - .13), v(a * (w - .29), 3.23, depth + reach - .13),
                      .058, metal, 5);
            else
                m.rod(v(a * (w - .38), 4.38, depth), v(a * (w - .38), 3.44, depth + reach), .028, metal, 5);
        }
        for (int row = 2; row < floors; row++) {
            float y = story * row;
            float lip = style == 2 ? .91f : style == 1 ? .16f : .34f;
            m.box(v(0, y, depth + lip * .41), v(width + .09, .147, lip * 1.25), rim, 10);
            if (style == 2) {
                m.box(v(0, y + .94, depth + .91), v(width, .075, .075), metal, 5);
                for (int j = -5; j <= 5; j++)
                    m.box(v(w * j * .19, y + .49, depth + .91), v(.04, .94, .04), metal);
            }
        }
        if (style == 0 || style == 3)
            for (int j = -2; j <= 2; ++j)
                m.box(v(w * j / 3, story + (height - story) / 2, depth + .096), v(.094, height - story, .24),
                      rim, 5);
        if (variant % 3 == 0) {
            float x = w - .8;
            m.box(v(x, 4.81, depth + .85), v(.19, 1.08, 1.56), metal);
            for (float a : {-1.f, 1.f}) {
                m.frame(p + v3(side(f)) * (x + .101f * a) + up * 4.81f + v3(f) * .85f, v3(f) * a, up,
                        -v3(side(f)) * a);
                signText(m, V{}, 1.5, .95, 6 + key, false, tone);
            }
        }
    }
    m.frame();
}
void windmill(Mesh &m, V p, float t) {
    C white = rgb(0xf9f7ef);
    V crown = p + up * 62;
    m.rod(p - up, crown, 2.4, white, 0, 12, .97);
    m.box(crown, v(3.6, 3.8, 6.5), white);
    V hub = crown - Z * 3.62;
    m.blob(hub, v(1.9, 1.9, 2.22), white);
    for (int j = 0; j < 3; j++) {
        float a = t + j * 2 * kPi / 3;
        V f = v(sinf(a), cosf(a), 0), n = v(-f.y, f.x, 0);
        V mid = hub + f * 9, tip = hub + f * 29 - n * 2;
        m.quad(hub + n * .75, mid + n * 1.36, mid - n * 1.36, hub - n * .75, white);
        m.tri(mid + n * 1.36, mid - n * 1.36, tip, white);
    }
}
