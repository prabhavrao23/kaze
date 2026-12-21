#pragma once
#include "Scenery.hpp"
const C black = rgb(0x12161b), rubber = rgb(0x212226), silver = rgb(0xbbc5cb);
struct Pose {
    V o, x, y, z;
    simd_float4 livery = {}, crush = {}, wheels = {};
};
Pose carPose(P p, float yaw, float roll = 0, float pitch = 0) {
    P f = dir(yaw), s = side(f);
    V z = unit(ground(p + f) - ground(p - f) + up * pitch * 2);
    V x = unit(ground(p + s) - ground(p - s) + up * roll * 2);
    V y = unit(simd_cross(z, x));
    return {ground(p, .153), unit(simd_cross(y, z)), y, z};
}
// Parametric body surfaces. Smooth the normals inside a panel, while
// retaining the creases at panel joins and the edge of each wheel arch.
inline bool previewMesh = false;
template <class Sample> void surface(Mesh &m, int across, int along, C color, int material, Sample sample) {
    if (previewMesh) {
        across = max(2, across / 4);
        along = max(2, along / 4);
    }
    vector<V> positions((across + 1) * (along + 1)), normals(positions.size());
    auto idx = [&](int i, int j) { return clamp(i, 0, across) + (across + 1) * clamp(j, 0, along); };
    for (int j = 0; j <= along; j++)
        for (int i = 0; i <= across; i++)
            positions[idx(i, j)] = sample(float(i) / across, float(j) / along);
    for (int j = 0; j <= along; j++)
        for (int i = 0; i <= across; i++) {
            V u = positions[idx(i + 1, j)] - positions[idx(i - 1, j)];
            V w = positions[idx(i, j + 1)] - positions[idx(i, j - 1)];
            V n = unit(simd_cross(u, w));
            normals[idx(i, j)] = simd_length_squared(n) > .6 ? n : up;
        }
    auto point = [&](int i, int j) {
        int k = idx(i, j);
        m.vert(positions[k], normals[k], color, material);
    };
    for (int j = 0; j < along; j++)
        for (int i = 0; i < across; i++) {
            point(i, j);
            point(i + 1, j);
            point(i + 1, j + 1);
            point(i + 1, j + 1);
            point(i, j + 1);
            point(i, j);
        }
}
template <class Sample> void piping(Mesh &m, int steps, float radius, C col, int mat, Sample sample) {
    if (previewMesh)
        steps = max(3, steps / 3);
    V prev = sample(0.f);
    for (int i = 1; i <= steps; i++) {
        V next = sample(float(i) / steps);
        m.rod(prev, next, radius, col, mat, 6);
        prev = next;
    }
}
float bell(float x) {
    return expf(-x * x);
}
const C carbon = rgb(0x17191e), glass = rgb(0x263145), chrome = rgb(0xbfc5ce);
struct Coachwork {
    int type;
    bool rs, mx, lam, mid, coupe;
    C paint;
    float length, width, roof, axle, radius, base, back, front;
    Coachwork(int type)
        : type(type), rs(type == RS), mx(type == Miata), lam(type == Huracan),
          mid(lam || (type >= Stingray && type <= Chiron)),
          coupe((type >= GR86 && type <= GTR) || type == E92 || type == F82) {
        auto &c = cars[type];
        paint = rgb(c.paint);
        length = c.length;
        width = c.width;
        roof = c.height;
        axle = c.axle;
        radius = c.radius;
        base = mx ? .182f : coupe ? .165f : .144f;
        back = length - .32f;
        front = length - .35f;
    }
    // Roof and pillar stations relative to the wheelbase center.
    struct Profile {
        float rear, rake, foot, half, deck, flare, waist;
    };
    static constexpr Profile profiles[CarCount] = {
        {-.412, .254, 1.077, .653, -1.772, .018, .023}, {-.440, .152, .762, .676, -1.35, 0, .012},
        {-.572, .381, 1.43, .683, -1.541, .022, .086},  {-.648, .014, .912, .685, -1.59, .016, .028},
        {-.553, .038, .831, .645, -1.708, .042, .062},  {-.592, .063, .906, .72, -1.858, .03, .036},
        {-.779, .092, .974, .705, -1.806, .037, .033},  {-.91, .097, 1.086, .694, -1.739, .024, .02},
        {-.502, .375, 1.328, .693, -1.739, .02, .09},   {-.688, .321, 1.285, .697, -1.617, .02, .05},
        {-.582, .357, 1.369, .639, -1.654, .039, .07},  {-.515, .319, 1.284, .614, -1.681, .04, .083},
        {-.437, .355, 1.333, .588, -1.722, .046, .086}, {-.382, .388, 1.463, .579, -1.632, .038, .102},
        {-.642, .341, 1.223, .673, -1.611, .029, .042}, {-.762, .091, .936, .729, -1.512, .023, .018},
        {-.789, .064, .953, .708, -1.766, .04, .035}};
    float halfWidth(float z) const {
        float swell = 0;
        if (type == LaFerrari || type == P1 || type == M720)
            swell = .024f * bell((z + axle) / .55f) - .076f * bell(z / .65f);
        if (type == F8 || type == Supra || type == Chiron)
            swell = -.037f * bell((z + .16f) / .63f);
        if (rs || mx)
            swell = -.026f * bell(z / .64f) - .047f * smooth((fabsf(z) - axle) / .82f);
        if (type == GTR || type == Mustang)
            swell = .019f * bell((z + .75f) / .9f);
        return width * (swell + profiles[type].flare * bell((z + axle) / .75f) + .955f +
                        .062f * bell((z + axle) / .62f) + .037f * bell((z - axle) / .59f) - .012f * z);
    }
    float belt(float z) const {
        float r = bell((z + axle) / .71f), f = bell((z - axle) / .59f);
        float duck = (type == Supra  ? .106f
                      : type == GR86 ? .048f
                      : type == M4   ? .078f
                                     : 0.f) *
                     smooth((-z - 1.60f) / .43f);
        // Set the shoulder at the axle and the overhang independently.
        // This leaves wheel clearance as the nose falls towards the splitter.
        static constexpr float overhang[CarCount] = {-.046f, -.018f, -.036f, .002f, -.047f, .021f,
                                                     .026f,  .024f,  -.043f, .018f, -.048f, -.033f,
                                                     -.053f, -.041f, .019f,  .001f, .012f};
        float rake = overhang[type] * smooth((z - axle) / .62f);
        if (type == Mustang || type == GTR)
            rake += .028f * smooth((-z - .36f) / 1.09f);
        if (type == P1 || type == M720 || type == F8)
            rake += .057f * r - .037f * bell(z / .6f);
        if (mx)
            rake -= .044f * bell(z / .79f);
        return duck + rake +
               (mid     ? (type == LaFerrari ? .732f : .759f)
                : mx    ? .761f
                : coupe ? (type == GTR       ? .886f
                           : type == Mustang ? .868f
                                             : .834f)
                        : .821f) +
               r * .077f + f * .067f - .042f * z - .226f * smooth((z - axle) / 1.13f) -
               (mid     ? .022f
                : coupe ? .044f
                        : .121f) *
                   smooth((-z - axle) / 1.125f);
    }
    float panelWidth(float z, float y) const {
        float waist = bell((y - .438f) / .11f) * bell(z / .84f);
        float foot = smooth((.399f - y) / .24f);
        float shoulder = smooth((y - (belt(z) - .15f)) / .15f);
        float rocker = .045f + (mx ? .112f : mid ? .098f : .063f) * smooth((fabsf(z) - axle) / .8f);
        float flare = .024f * bell((y - belt(z) + .138f) / .049f) * bell(z / 1.225f);
        return halfWidth(z) - waist * profiles[type].waist - foot * rocker -
               shoulder * (mid ? .027f : .052f) + flare;
    }
    V tail(float x, float y, float offset = 0, bool nose = false) const {
        float z = nose ? front : -back;
        float a = fabsf(x);
        // Curvature at the center and the corners of each bumper.
        // Keep a shared endpoint with the flanks at |x| = 1.
        struct Bumper {
            float snout, tail, corner;
        };
        static constexpr Bumper shapes[CarCount] = {
            {.185, .174, 4.8},  {.203, .16, 4.6},  {.195, .026, 11.2}, {.115, .087, 6.7},  {.209, .147, 5.3},
            {.046, .043, 10.3}, {.088, .058, 9.1}, {.075, .044, 8.8},  {.217, .041, 10.3}, {.082, .053, 10.1},
            {.189, .133, 6.8},  {.177, .119, 7.6}, {.186, .2, 6.1},    {.202, .164, 7.3},  {.158, .075, 7.2},
            {.102, .115, 6.8},  {.069, .074, 8.6}};
        auto shape = shapes[type];
        float bend = nose ? shape.snout : shape.tail;
        float arc = bend * a * a + (.32f - bend) * powf(a, shape.corner);
        if (nose && (lam || type == Stingray || type == LaFerrari))
            arc += .068f * a * (1 - a);
        float lip = .024f * bell((y - .485f) / .085f) - .055f * smooth((.36f - y) / .19f) -
                    .041f * smooth((y - .65f) / .19f);
        if (!nose) {
            float cut = type == M720 || type == P1 ? .136f : lam || type == F8 ? .096f : mx ? .046f : .063f;
            lip -= cut * smooth((.36f - y) / .23f);
        }
        if (type >= GR86 && !nose)
            lip += .041f * bell((y - .78f) / .095f) - .08f * bell((y - .23f) / .1f);
        if (nose && (type == Supra || type == LaFerrari || type == P1))
            lip += .069f * bell(x / .235f) * smooth((y - .21f) / .39f);
        float depth = length - arc * (nose ? .35f / .32f : 1) + lip * (1 - a * a) +
                      (offset > 0 ? offset * .62f : offset);
        return v(panelWidth(z, y) * x, y, (nose ? 1 : -1) * depth);
    }
    V deck(float x, float t) const {
        float z = mixf(-back, front, t);
        float cross = 1 - x * x;
        float y = belt(z);
        V rear = tail(x, belt(-back)), hood = tail(x, belt(front), 0, true);
        float end = mixf(rear.z, hood.z, t);
        float round = .083f * sqrtf(max(0.f, cross)) - .048f * cross;
        float arch = (.036f * bell((z + axle) / .76f) + .051f * bell((z - axle) / .69f)) *
                     bell((fabsf(x) - .81f) / .154f);
        if (type == LaFerrari || type == F8 || type == P1) {
            arch += bell((z + axle) / .65f) * (.075f * bell((fabsf(x) - .743f) / .19f) - .045f * cross);
        }
        if (type == E92)
            round += .064f * bell(x / .32f) * bell((z - 1.2f) / .57f);
        if (type == F82)
            round += .042f * bell((fabsf(x) - .446f) / .082f) * smooth(z / 1.23f);
        if (type == Mustang || type == Chiron)
            round += .032f * bell(x / .47f);
        if (rs || mx) {
            round -= .042f * cross * bell((z - 1.49f) / .68f);
            arch += (rs ? .069f : .028f) * bell((fabsf(x) - .769f) / .215f) * bell((z - 1.59f) / .48f);
        }
        if (lam || type == Stingray || type == LaFerrari || type == Supra || type == F8) {
            float ridge = type == Supra ? .30f : .49f;
            round += (.036f * bell((fabsf(x) - ridge) / .079f) - .046f * cross) * smooth((z - .76f) / .94f);
        }
        y += (round + arch) * smooth(t * 12) * smooth((1 - t) * 11);
        return v(panelWidth(z, belt(z)) * x, y, end);
    }
    V flank(float sign, float z, float y, float delta = 0) const {
        return v(sign * (panelWidth(z, y) + delta), y, z);
    }
    float bottom(float z) const {
        float dz = fabsf(fabsf(z) - axle);
        float r = radius + .031f;
        if (dz >= r + .024f)
            return base;
        return mixf(base, radius + sqrtf(max(0.f, r * r - dz * dz)), 1 - smooth((dz - r + .008f) / .032f));
    }
    void shell(Mesh &m) {
        for (bool nose : {false, true}) {
            float z = nose ? front : -back;
            surface(m, 64, 22, paint, 3,
                    [&](float u, float t) { return tail(2 * u - 1, mixf(base, belt(z), t), 0, nose); });
        }
        surface(m, 52, 62, paint, 3, [&](float a, float b) { return deck(2 * a - 1, b); });
        m.box(v(0, .201, 0), v(width * 1.57, .101, 2 * length - .39), black, 13);
        for (float s : {-1.f, 1.f}) {
            surface(m, 184, 18, paint, 3, [&](float a, float b) {
                float z = mixf(-back, front, a);
                return flank(s, z, mixf(bottom(z), belt(z), b));
            });
            for (float e : {-1.f, 1.f}) {
                float r = radius + .024f;
                auto arch = [&](float a, float delta, float push) {
                    float angle = mixf(-.32f, kPi + .32f, a);
                    float z = axle * e + cosf(angle) * (r + delta);
                    return flank(s, z, radius + sinf(angle) * (r + delta), push);
                };
                surface(m, 56, 3, black, 13, [&](float a, float b) { return arch(a, -.003f, -b * .31f); });
                surface(m, 56, 5, rs ? carbon : paint, rs ? 13 : 3,
                        [&](float a, float b) { return arch(a, b * .025f, .007f + .009f * sinf(b * kPi)); });
                m.rod(v(s * (width - .35f), radius, axle * e), v(s * (width - .234f), radius, axle * e), r,
                      black, 13, 36);
            }
            surface(m, 36, 4, carbon, 13, [&](float a, float b) {
                float z = (2 * a - 1) * (axle - radius - .042f);
                return flank(s, z, base - .017f + b * .091f, .024f + .028f * sinf(kPi * b));
            });
            // Door seams, intake, sill trim, recessed handle.
            for (float d : {-1.f, 1.f})
                piping(m, 22, .0034, black, 0, [&](float a) {
                    float z = d * (.665f - .13f * smooth((.27f - a) / .27f)) - .015f;
                    return flank(s, z, mixf(.246f, belt(z), a), .004f);
                });
            m.rod(flank(s, -.57, .703, .009), flank(s, -.405, .703, .009), .017, carbon, 13);
            m.rod(flank(s, -.565, .707, .014), flank(s, -.421, .707, .014), .011, paint, 3);
            if (mid) {
                sideInlet(m, s);
            } else if (rs) {
                surface(m, 4, 14, carbon, 15, [&](float a, float b) {
                    float z = -.75f - .13f * a + (lam ? .26f : .052f) * (1 - b);
                    return flank(s, z, .282 + b * (lam ? .414 : .28), .018f);
                });
                for (int j = 0; j < 3; j++) {
                    float y = .37f + j * .058f;
                    m.rod(flank(s, -.886, y, .02), flank(s, -.706, y, .023), .009, rubber, 5);
                }
            }
        }
    }
    void cabin(Mesh &m) {
        const Profile &shape = profiles[type];
        float rearStart = shape.rear, windTop = shape.rake, windBase = shape.foot,
              roofWidth = width * shape.half;
        auto canopy = [&](float u, float z, float lower, float fringe) {
            float lowerWidth = width * (lam                              ? .89f
                                        : type == Mustang || type == E92 ? .892f
                                        : type == P1 || type == M720     ? .792f
                                                                         : .862f);
            return v(u * mixf(roofWidth, lowerWidth, lower),
                     roof - (.043f + .041f * lower) * u * u - (roof - belt(z) + .027f) * lower + fringe, z);
        };
        auto windshield = [&](float x, float t) {
            float z = mixf(windTop, windBase, t);
            V p = canopy(x, z, t, 0);
            p.z += .089f * (1 - x * x) + .066f * sinf(t * kPi);
            p.y += .024f * sinf(t * kPi);
            return p;
        };
        surface(m, 36, 16, glass, 4, [&](float u, float t) { return windshield(u * 2 - 1, t); });
        for (float s : {-1.f, 1.f}) {
            piping(m, 26, .032f, paint, 3, [&](float a) { return windshield(s, a); });
            piping(m, 26, .014f, black, 13, [&](float a) { return windshield(s * .951f, a); });
            V basePt = flank(s, .57f, belt(.57f) - .014f);
            V mirror = v(s * (width + .106f), mx ? .93 : .986, .515);
            m.rod(basePt, mirror, .026, carbon, 13, 10, .021);
            m.blob(mirror, v(.123, .061, .089), mx ? paint : carbon, 3, 22, 12);
            m.blob(mirror - Z * .063, v(.106, .041, .026), rgb(0x7b8491), 5, 20, 10);
        }
        if (mx) {
            piping(m, 28, .037f, black, 13, [&](float a) { return windshield(a * 2 - 1, 0); });
            m.box(v(0, .80, -.125), v(1.34, .066, 1.32), black);
            m.blob(v(0, .827, -.757), v(.73, .051, .197), rubber, 13, 36, 12);
            for (float s : {-1.f, 1.f}) {
                m.blob(v(s * .349, .903, -.492), v(.245, .189, .107), rubber, 13, 24, 14);
                m.blob(v(s * .349, 1.092, -.48), v(.134, .109, .087), carbon, 13, 18, 12);
                piping(m, 28, .027f, silver, 5, [&](float t) {
                    return v(s * .346 + .183 * cosf(t * kPi), .835 + .356 * sinf(t * kPi), -.637);
                });
            }
            m.blob(v(-.35, .912, -.267), v(.235, .201, .151), black, 13, 24, 12);
            m.blob(v(-.35, 1.111, -.253), v(.123, .143, .148), silver, 3, 20, 12);
            m.blob(v(-.35, 1.119, -.188), v(.125, .058, .099), black, 4, 20, 14);
            return;
        }
        float rearBottom = shape.deck;
        auto rearGlass = [&](float x, float t) {
            float z = mixf(rearStart, rearBottom, t);
            V p = canopy(x, z, t, 0);
            p.y += (lam ? .011f : rs ? .081f : type == E92 ? .029f : .053f) * sinf(kPi * t);
            p.z -= .12f * (1 - x * x) + .052f * sinf(kPi * t);
            return p;
        };
        bool darkTop = type == E92 || type == F82 || type == LaFerrari || type == P1 || type == M720 ||
                       type == M4 || type == Chiron;
        surface(m, 34, 15, darkTop ? carbon : paint, darkTop ? 13 : 3, [&](float a, float b) {
            float x = 2 * a - 1;
            float rise = .037f;
            if (type == Supra)
                rise += .041f * bell((fabsf(x) - .48f) / .31f);
            return rearGlass(x, 0) * (1 - b) + windshield(x, 0) * b + up * rise * sinf(kPi * b);
        });
        surface(m, 32, 16, glass, 4, [&](float a, float b) { return rearGlass((2 * a - 1) * .845, b); });
        for (float s : {-1.f, 1.f}) {
            surface(m, 12, 18, paint, 3, [&](float a, float b) {
                V p = rearGlass(s * (.84f + .16f * a), b);
                p.y += .017f * sinf(a * kPi);
                return p;
            });
            piping(m, 18, .012, black, 13, [&](float a) { return rearGlass(s * .84f, a); });
            auto window = [&](float t, float h) {
                V left = rearGlass(s, h), right = windshield(s, h);
                V p = left * (1 - t) + right * t;
                p.y -= h * (mid ? .048f : .026f) * sinf(kPi * t);
                p.y += smooth((.36f - t) / .34f) * h *
                       (type == F82 || type == E92 ? .099f
                        : mid                      ? .126f
                                                   : .072f);
                p.x += s * .045f * sinf(h * kPi);
                return p;
            };
            surface(m, 30, 16, glass, 4, window);
            if (!previewMesh) {
                piping(m, 32, .009f, type == E92 || type == GTR ? chrome : rubber, type == E92 ? 5 : 13,
                       [&](float t) { return window(t, 1.f) + X * (s * .008f); });
                piping(m, 20, .008f, rubber, 13, [&](float t) {
                    float x = (type == E92 || type == F82 ? .32f : .25f) + .016f * t;
                    return window(x, t) + X * (s * .006f);
                });
            }
            for (float edge : {0.f, 1.f})
                piping(m, 26, .019, black, 13, [&](float a) { return window(a, edge); });
            piping(m, 28, .026, paint, 3, [&](float a) { return window(a, 0) + up * .006f; });
            piping(m, 16, .038, black, 13,
                   [&](float a) { return window(mixf(.05f, .309f, a), a) + X * .008f * s; });
            surface(m, 8, 16, paint, 3,
                    [&](float a, float b) { return window(a * b * .193f, b) + X * s * .024f + up * .004; });
        }
        if (type == LaFerrari || type == P1 || type == F8 || type == Chiron) {
            // Glass engine cover tapers between the rear buttresses.
            for (float sign : {-1.f, 1.f}) {
                auto edge = [&](float t) { return .84f - (type == Chiron ? .25f : .568f) * t; };
                surface(m, 16, 23, paint, 3, [&](float a, float t) {
                    V p = rearGlass(sign * mixf(edge(t), .982f, a), t);
                    return p + up * (.019f + .073f * sinf(kPi * a) * sinf(kPi * t));
                });
                piping(m, 32, .014, carbon, 13,
                       [&](float t) { return rearGlass(sign * edge(t), t) + up * .023; });
                for (int j = 0; j < 5; j++) {
                    float t = .36f + j * .113f;
                    surface(m, 16, 3, carbon, 13, [&](float a, float h) {
                        float b = t + h * .047f;
                        return rearGlass(sign * mixf(edge(b) + .06f, .794f, a), b) +
                               up * (.028f + .073f * sinf(kPi * a) * sinf(kPi * b));
                    });
                }
            }
        }
        if (!previewMesh && !mid) {
            for (int row = 1; row < 10; row++) {
                float y = .21f + row * .071f;
                piping(m, 18, .00165f, rgb(0x393939), 13,
                       [&](float t) { return rearGlass(1.56f * t - .78f, y) - Z * .006f; });
            }
        }
        if (type == P1) {
            m.blob(v(0, roof + .024f, -.24f), v(.167, .066, .35), carbon, 13, 24, 12);
            m.blob(v(0, roof + .041f, .027), v(.134, .043, .067), black, 15, 24, 10);
        }
        if (type == M4)
            for (float side : {-1.f, 1.f})
                piping(m, 24, .011, rgb(0xbf3030), 3, [&](float u) {
                    float x = .875f * side;
                    return rearGlass(x, 0) * (1 - u) + windshield(x, 0) * u +
                           up * (.008f + .037f * sinf(kPi * u));
                });
        if (lam || type == F8)
            for (int i = 0; i < 7; i++) {
                float t = .083 + i * .123;
                surface(m, 24, 3, carbon, 13, [&](float u, float h) {
                    return rearGlass((2 * u - 1) * .844f, t + h * .063f) + up * (.039f - .011f * h);
                });
                piping(m, 24, .0065f, rgb(0x77899a), 5,
                       [&](float u) { return rearGlass((2 * u - 1) * .844f, t + .063f) + up * .028f; });
            }
    }
#include "Trim.hpp"
    void fascia(Mesh &m) {
        bodyDetails(m);
        // Register each trim strip against the same curved bumper as the paint.
        auto strip = [&](float x, float xmax, float y, float yMax, C color, int material, float offset,
                         bool nose = false, float lift = 0.f) {
            surface(m, 32, 4, color, material, [&](float a, float b) {
                float u = mixf(x, xmax, a);
                return tail(u, mixf(y, yMax, b) + lift * u * u, offset, nose);
            });
        };
        C lens = rgb(0x74131f), led = rgb(0xda1722), matte = rgb(0x303033);
        strip(-1, 1, base - .036, base + .118, carbon, 13, .025);
        strip(-1, 1, base - .034, base - .008, black, 5, .046);
        for (float s : {-1.f, 1.f}) {
            noseDetails(m, s);
            if (rs) {
                // The four-point lamps and the lens seal follow the front fender.
                auto lensPoint = [&](float x, float y) {
                    float t = .946f + .048f * y;
                    V center = deck(s * (.778f + .181f * x - .018f * y), t);
                    return center + (up + Z * .33f) * (.012f + .032f * max(0.f, 1 - x * x - y * y));
                };
                auto lensRing = [&](float a, float r) {
                    return lensPoint(r * cosf(2 * kPi * a), r * sinf(2 * kPi * a));
                };
                surface(m, 36, 9, glass, 4, lensRing);
                piping(m, 36, .013f, black, 13, [&](float a) { return lensRing(a, 1); });
                piping(m, 36, .005f, chrome, 5, [&](float a) { return lensRing(a, .88f) + up * .004; });
                for (float x : {-.405f, .405f})
                    for (float y : {-.38f, .38f}) {
                        V center = lensPoint(x, y);
                        m.blob(center + up * .004, v(.044, .024, .046), carbon, 5, 12, 7);
                        m.blob(center + up * .021 + Z * .01, v(.031, .015, .032), rgb(0xd2eeff), 6, 12, 6);
                    }
                for (int i = 0; i < 4; i++) {
                    piping(m, 14, .016, carbon, 13, [&](float a) {
                        return deck(s * (.697f + a * .234f), .759f + i * .019f) + up * .01f;
                    });
                }
            } else if (type == E92 || type == F82) {
                const bool classic = type == E92;
                float height = classic ? .086f : .11f;
                auto rim = [&](float t, float a, float offset) {
                    float angle = t * 2 * kPi;
                    float x = .232f + a * .196f * cosf(angle);
                    return tail(s * x, .565f + height * a * sinf(angle) + .028f * x, offset, true);
                };
                surface(m, 28, 4, black, 13, [&](float t, float a) { return rim(t, a, .043f); });
                piping(m, 40, .013, classic ? chrome : carbon, 5, [&](float t) { return rim(t, 1, .059); });
                for (int j = 1; j <= 10; j++) {
                    float x = (j - 5.5f) * .175f;
                    float h = height * sqrtf(1 - x * x) * .93f;
                    m.rod(tail(s * (.232f + x * .196f), .571f - h, .06f, true),
                          tail(s * (.232f + x * .196f), .571f + h, .06f, true), .006f, matte, 5);
                }
                strip(s * .46, s * .925, .49, .65, glass, 4, .037, true, .023);
                for (float x : {.578f, .788f}) {
                    piping(m, 24, .009f, classic ? rgb(0xffefd1) : rgb(0xe1f4ff), 6, [&](float t) {
                        float a = (.32f + 1.37f * t) * kPi;
                        return tail(s * (x + .081f * sinf(a)), .596f + .065f * cosf(a), .054f, true);
                    });
                }
            }
            if (type >= GR86) {
                // Contour the signature lighting and vents to the bumper.
                bool rounded = type == GTR || type == F8 || type == LaFerrari;
                bool arc = type == P1 || type == M720;
                float waist = belt(-back);
                float ht = waist - .14f;
                if ((mid && type != F8 && type != Stingray && type != LaFerrari) || type == Mustang)
                    strip(-.01 * s, .966 * s, mid ? ht - .157 : ht - .133, ht + .108, carbon, 15, .022);
                if (type == Stingray || type == M720) {
                    strip(s * .291, s * .966, ht - .196f, ht + .095f, carbon, 15, .026);
                }
                if (type == GR86) {
                    strip(.0f, s * .69f, ht + .049f, ht + .095f, black, 13, .045);
                    strip(.0f, s * .53f, ht + .053f, ht + .067f, lens, 16, .05);
                }
                if (type == E92 || type == F82) {
                    const bool classic = type == E92;
                    auto lamp = [&](float t, float a, float z) {
                        float rise = classic ? .022f * t : .057f * t;
                        float depth = classic ? .123f + .091f * smooth((t - .32f) * 12)
                                              : .116f + .061f * smooth((t - .43f) * 7);
                        return tail(s * (.382f + .583f * t), ht + .068f + rise - a * depth, z);
                    };
                    surface(m, 36, 6, lens, 13, [&](float t, float a) { return lamp(t, a, .046f); });
                    for (float h : {.24f, .51f, .79f})
                        piping(m, 34, .012f, led, 16,
                               [&](float t) { return lamp(.04f + .925f * t, h - .16f * powf(t, 6), .059f); });
                    piping(m, 10, .008, black, 13,
                           [&](float u) { return lamp(classic ? .32f : .441f, u, .061f); });
                    piping(m, 28, classic ? .018 : .011, classic ? paint : carbon, classic ? 3 : 13,
                           [&](float u) { return deck(s * .914f * u, .012f) + up * (.026f + .012f * u); });
                    strip(.21 * s, .693 * s, .201, .35, carbon, 13, .033);
                    surface(m, 9, 2, carbon, 13, [&](float a, float b) {
                        return flank(s, .70f + .224f * a, .713f + .061f * b + .076f * a, .026);
                    });
                } else if (rounded) {
                    for (int j = 0; j < (type == LaFerrari ? 1 : 2); j++) {
                        float x = type == LaFerrari ? .766f : j ? .797f : .537f;
                        float radius = type == LaFerrari ? .126f : type == GTR ? (j ? .12f : .094f) : .102f;
                        auto lamp = [&](float t, float a, float offset) {
                            float theta = t * 2 * kPi;
                            return tail((x + a * cosf(theta)) * s, ht + a * sinf(theta), offset);
                        };
                        surface(m, 44, 6, lens, 13,
                                [&](float t, float a) { return lamp(t, a * radius, .044); });
                        piping(m, 46, .012, black, 13, [&](float t) { return lamp(t, radius, .05); });
                        piping(m, 46, .019, led, 16, [&](float t) { return lamp(t, radius * .71f, .057); });
                        piping(m, 42, .006, chrome, 5, [&](float t) { return lamp(t, radius * .42f, .063); });
                    }
                } else if (type == Mustang) {
                    for (int j = 0; j < 3; j++) {
                        float x = .438f + j * .17f;
                        for (int k = 0; k < 2; k++)
                            surface(m, 10, 12, k ? led : lens, k ? 16 : 13, [&](float u, float t) {
                                return tail(
                                    s * (x + (u - .5f) * (k ? .057f : .115f) + .043f * fabsf(2 * t - 1)),
                                    ht + (t - .5f) * .209f, k ? .077f : .058f);
                            });
                    }
                } else if (arc) {
                    for (int j = 0; j < 2; j++)
                        piping(m, 42, j ? .013f : .035f, j ? led : black, j ? 16 : 13, [&](float t) {
                            float x = type == P1 ? .27f + .65f * sinf(t * 2.32f) : .39f + .566f * t;
                            float y = ht + (type == P1 ? .049f + .037f * sinf(5 * t) - .235f * t * t
                                                       : .031f * cosf(3 * t) + .113f * t);
                            return tail(s * x, y, j ? .091f : .055f);
                        });
                } else if (type == Chiron) {
                    strip(-.01 * s, .994 * s, ht + .008, ht + .036, led, 16, .071, false, -.012);
                } else {
                    int parts = type == Stingray ? 2 : 1;
                    for (int j = 0; j < parts; j++) {
                        float start = parts == 2   ? .399f + .295f * j
                                      : type == M4 ? .317f
                                      : type == R8 ? .475f
                                                   : .424f;
                        float end = parts == 2 ? start + .25f : .965f;
                        auto lamp = [&](float t, float a, float z) {
                            float rise = type == Supra ? .062f * sinf(kPi * t)
                                         : type == R8  ? -.016f * t
                                                       : .051f * t;
                            return tail(s * (start + (end - start) * t + .017f * a), ht + rise + .071f * a,
                                        z);
                        };
                        surface(m, 28, 5, black, 13,
                                [&](float t, float a) { return lamp(t, 2 * a - 1, .037); });
                        piping(m, 29, .017, led, 16, [&](float t) { return lamp(t, .55f, .058); });
                        piping(m, 23, .012, led, 16, [&](float t) {
                            return lamp(.98f - t * .845f, -.55f + .98f * t * t * t * t, .059);
                        });
                        if (type == R8 || type == M4)
                            for (int l = 0; l < 5; l++)
                                m.rod(lamp(.44f + l * .099f, -.69, .057), lamp(.51f + l * .099f, .49, .057),
                                      .013, lens, 16);
                    }
                }
                if (type == LaFerrari || type == F8 || arc || type == Chiron) {
                    strip(s * .275, s * .901, .235, .419, carbon, 15, .028);
                    strip(s * .227, s * .887, .428, .448, chrome, 13, .035, false, .024);
                    strip(s * .226, s * .917, .465, .508, carbon, 13, .038, false, .03);
                    for (int j = 0; j < 4; j++)
                        strip(s * .423, s * .918, .467 + j * .019, .475 + j * .019, rgb(0x37383a), 13, .041,
                              false, .025);
                    for (int j = 0; j < 6; j++) {
                        float k = .012f + j * .018f;
                        surface(m, 19, 2, carbon, 13, [&](float u, float a) {
                            return deck(s * (.27f + .377f * u), k + a * .009f) + up * .021f;
                        });
                    }
                    if (type == LaFerrari || type == Chiron)
                        surface(m, 16, 8, carbon, 13, [&](float u, float t) {
                            return deck(s * u * (.143f + .111f * t), t * .117f) + up * .021f;
                        });
                }
                bool pair = type == E92 || type == F82 || type == Mustang || type == M4 || type == GTR ||
                            type == Stingray || type == LaFerrari || type == Chiron;
                bool high = type == M720 || type == P1 || type == F8;
                float x = type == P1       ? .103f
                          : type == M720   ? .36f
                          : type == E92    ? .326f
                          : type == F82    ? .438f
                          : type == M4     ? .49f
                          : type == Chiron ? .264f
                                           : .69f;
                for (int j = 0; j < (pair ? 2 : 1); j++) {
                    float rr = pair ? .057f : .076f;
                    V p = tail(s * (x + (pair ? (j ? -.082f : .082f) : 0)),
                               high                ? (type == P1 ? .582f : .496f)
                               : type == LaFerrari ? .322f
                                                   : .286f,
                               .079);
                    m.rod(p + Z * .16, p + Z * .012, rr * 1.14, carbon, 13, previewMesh ? 9 : 28);
                    m.rod(p + Z * .02, p, rr, chrome, 5, previewMesh ? 9 : 28);
                    m.rod(p, p - Z * .007f, rr * .86f, rgb(0x090c0f), 13, previewMesh ? 9 : 28);
                }
                if (type == R8 || type == GTR || type == LaFerrari || type == P1 || type == Chiron ||
                    type == Stingray) {
                    float lift = type == R8          ? .135f
                                 : type == GTR       ? .163f
                                 : type == P1        ? .223f
                                 : type == LaFerrari ? .138f
                                 : type == Chiron    ? .128f
                                                     : .037f;
                    V root = tail(.56f * s, waist - .016f, -.154f);
                    m.rod(root, root + up * (lift + .04f), .035, carbon, 13);
                    bool painted = type == Supra || type == GTR || type == LaFerrari;
                    surface(m, 24, 7, painted ? paint : carbon, painted ? 3 : 13, [&](float t, float a) {
                        return tail(s * t * .895f, waist - .014f, -.245f + .226f * a) +
                               up * (lift + .039f * a + .021f * t * t);
                    });
                    piping(m, 24, .013f, carbon, 13, [&](float t) {
                        return tail(s * t * .895f, waist - .014f, -.019f) +
                               up * (lift + .039f + .021f * t * t);
                    });
                }
            } else if (mx) {
                surface(m, 36, 6, lens, 3, [&](float a, float b) {
                    float x = .7f + .268f * b * cosf(a * 2 * kPi);
                    return tail(s * x, .578f + .116f * b * sinf(a * 2 * kPi) + .04f * x, .019f);
                });
                for (float i : {-.114f, .114f}) {
                    for (int j = 0; j < 3; j++) {
                        float r = (j == 0 ? .081f : j == 1 ? .067f : .043f);
                        C light = j == 0  ? black
                                  : i > 0 ? (j == 1 ? led : rgb(0xae131d))
                                          : (j == 1 ? rgb(0xe05a15) : silver);
                        surface(m, 32, 6, light,
                                j == 0  ? 13
                                : i > 0 ? 16
                                        : 5,
                                [&](float a, float b) {
                                    return tail(s * (.7f + i + r * b * cosf(2 * kPi * a) / width),
                                                .607f + r * b * sinf(2 * kPi * a),
                                                .026f + j * .004f + .005f * (1 - b));
                                });
                    }
                }
            } else if (lam) {
                strip(s * .345, s * .962, .42, .708, black, 15, .022, false, .019);
                strip(s * .362, s * .964, .585, .704, rubber, 13, .027, false, .021);
                strip(s * .421, s * .944, .605, .623, lens, 16, .033, false, .017);
                for (int j = 0; j < 3; j++) {
                    float x = s * (.457f + .161f * j);
                    for (float u : {-1.f, 1.f})
                        piping(m, 8, .0105f, led, 16, [&](float a) {
                            return tail(x + s * .114f * a, .641f + u * a * .036f + .025 * x * x, .043);
                        });
                }
                strip(s * .735, s * .921, .341, .357, lens, 6, .025);
            } else {
                strip(s * .622, s * .946, .326, .531, black, 15, .017);
                strip(s * .659, s * .92, .36, .387, lens, 16, .022);
                strip(s * .43, s * .559, .409, .443, black, 13, .018);
                strip(s * .441, s * .548, .413, .434, lens, 16, .024);
                for (int j = 0; j < 3; j++)
                    strip(s * .641, s * .943, .413 + j * .038, .425 + j * .038, matte, 13, .026);
                for (int k = 0; k < 3; k++) {
                    float height = .697f + k * .022f;
                    strip(.68 * s, .994 * s, height, height + .014, lens, 16, .046, false, .041);
                }
                V post = v(.477 * s, .937, -1.74);
                m.rod(post, post + v(.101 * s, .381, -.195), .034, carbon, 13);
                m.rod(post - Z * .222, post + v(.101 * s, .38, -.193), .033, carbon, 13);
                m.rod(post + v(.101 * s, .372, -.193), post + v(.101 * s, .354, -.383), .022, carbon, 13);
                auto end = [&](float y, float z) { return v(s * .932f, y, z); };
                m.quad(end(1.189, -1.866), end(1.206, -2.163), end(1.364, -2.218), end(1.298, -1.89), carbon,
                       13);
                m.rod(end(1.208, -2.163), end(1.363, -2.218), .011, paint, 3);
            }
            if (type < GR86 && (!mx || s > 0)) {
                V e = tail(s * (rs ? .104f : mx ? .638f : .568f), lam ? .498f : .24f, .128);
                float r = mx ? .064f : rs ? .089f : .099f;
                m.rod(e + Z * .208f, e, r, carbon, 5, 34);
                m.rod(e + Z * .034f, e - Z * .003f, r * .99f, chrome, 5, 36);
                m.rod(e, e - Z * .005f, r * .89f, black, 13, 36);
                m.rod(e, e - Z * .007f, r * .774f, rgb(0x060609), 0, 36);
            }
            // Recess the edge of the lower bumper into the diffuser.
            if (type >= GR86)
                strip(s * .21f, s * .825f, .165, .254, carbon, 13, .025);
            // Vanes below the diffuser, curved into the rear corners.
            for (int i = 0; i < 4; i++) {
                float x = s * (.275f + i * .147f);
                V a = tail(x, (coupe || mx) ? .145f : .105f, .062);
                m.box(a + v(0, .063, .081), v(.017, .124, .201), carbon, 13);
            }
        }
        if (rs) {
            strip(-.993, .993, .661, .786, carbon, 4, .023, false, .034);
            strip(-.98, .98, .736, .762, lens, 3, .031, false, .036);
            strip(-.99, .99, .743, .755, led, 16, .038, false, .036);
            strip(-.988, .988, .649, .666, paint, 3, .014, false, .034);
            strip(-.88, .88, .793, .81, black, 13, .034, false, .01);
            // UVs use the actual rear panel width and height for the chrome lettering.
            for (int i = 0; i < 20; i++) {
                float x = (i - 10) * .038f, b = x + .038f;
                auto badge = [&](float u, float y) { m.vert(tail(u, y, .034), -Z, v(u, y, 0), 17); };
                badge(x, .67);
                badge(b, .67);
                badge(b, .708);
                badge(x, .67);
                badge(b, .708);
                badge(x, .708);
            }
            // Swan-neck airfoil with a second adjustable flap and slim trailing edge.
            auto wing = [&](float x, float t) {
                float y = 1.244f + .027f * x * x + .036f * t * t;
                return v(.935 * x, y, -1.875f - t * .298f + .037 * x * x);
            };
            for (float s : {-1.f, 1.f})
                surface(m, 36, 10, carbon, 13, [&](float a, float b) {
                    return wing(2 * a - 1, b) + up * (s * (.009f + .013f * sinf(kPi * b)));
                });
            piping(m, 32, .009, paint, 3, [&](float t) { return wing(2 * t - 1, 1); });
            surface(m, 28, 8, carbon, 13, [&](float a, float b) {
                return wing(2 * a - 1, .62f + .36f * b) + up * (.042f + .008f * b);
            });
            for (int j = -12; j <= 12; j++) {
                V top = v(j * .046, .98, -1.713), bottom = v(j * .046, .883, -2.019);
                m.rod(top, bottom, .021, black, 13, 6);
                m.rod(top + up * .016, bottom + up * .016, .008, rubber, 5, 6);
            }
        } else if (lam) {
            strip(-.99, .99, .741, .773, carbon, 13, .023);
            strip(-.865, .865, .335, .385, black, 15, .016);
            strip(-.352, .352, .607, .707, carbon, 13, .027);
            strip(-.348, .348, .615, .625, rgb(0x686a6c), 5, .031);
            for (float a : {-1.f, 1.f}) {
                piping(m, 16, .012, carbon, 13,
                       [&](float t) { return tail(a * (.334f + .39f * t), .592 - .253f * t, .033); });
                piping(m, 16, .009, rgb(0x768391), 5,
                       [&](float t) { return tail(a * (.34f + .535f * t), .693 + .023f * t, .038); });
            }
            for (int i = 0; i < 4; i++) {
                float z = -1.81f - i * .063f, k = 1 - (back + z) / (front + back);
                for (float a : {-1.f, 1.f})
                    surface(m, 15, 2, carbon, 13, [&](float u, float w) {
                        return deck(a * (.305f + .376f * u), 1 - k - .009f * w) + up * .008f;
                    });
            }
        } else if (mx)
            strip(-.211, .211, .708, .738, lens, 16, .014);
        if (type >= GR86) {
            // Highlight the shoulders and break up the dark lower diffuser.
            for (float s : {-1.f, 1.f}) {
                piping(m, 18, .009, carbon, 13,
                       [&](float t) { return tail(s * (.34f + .579f * t), .199f + .064f * t, .052); });
                strip(s * .719, s * .945, .39, .407, led, 16, .047, false, .042);
                if (type == GTR || type == M4 || type == Mustang || type == E92 || type == F82)
                    strip(s * .424, s * .915, .228, .317, carbon, 13, .027);
                if (type == LaFerrari) {
                    strip(.01 * s, .072 * s, .525, .823, paint, 3, .038);
                    strip(.01 * s, .069 * s, .167, .246, carbon, 13, .046);
                }
            }
            // The three parallel strokes on the trunk echo the club mark.
            for (int j = -1; j <= 1; j++)
                m.rod(tail(j * .033f - .013f, .638, .057), tail(j * .033f + .013f, .689, .057), .0102, chrome,
                      5, 6);
        }
        // Plate with two fasteners and frame.
        V plate = tail(0,
                       mx                  ? .479f
                       : lam               ? .491f
                       : type == P1        ? .316f
                       : type == LaFerrari ? .392f
                                           : .424f,
                       .04);
        m.box(plate, v(.452, .197, .038), black, 13);
        V a = plate + v(-.21, .085, -.021), b = a + X * .42, c = b - up * .17, d = a - up * .17;
        auto text = [&](V p, float u, float w) { m.vert(p, -Z, v(u, w, 0), 18); };
        text(a, 0, 0);
        text(b, 1, 0);
        text(c, 1, 1);
        text(a, 0, 0);
        text(c, 1, 1);
        text(d, 0, 1);
        for (float s : {-1.f, 1.f})
            m.rod(plate + X * s * .174 + up * .055, plate + X * s * .174 + up * .055 - Z * .032, .01, silver,
                  5, 10);
    }
    void wheels(Mesh &m, float steering, float angle, float spin = 0) const {
        V o = m.origin, x = m.ex, y = m.ey, z = m.ez;
        for (float s : {-1.f, 1.f})
            for (float end : {-1.f, 1.f}) {
                float radius = this->radius;
                float offset = halfWidth(end * axle) - .026;
                V center = o + x * offset * s + y * radius + z * end * axle;
                float angleSteer = end < 0 ? 0 : steering * .41;
                V axleDir = (x * cosf(angleSteer) - z * sinf(angleSteer)) * s;
                V tangent = z * cosf(angleSteer) + x * sinf(angleSteer);
                m.frame(center, axleDir, y, tangent);
                int segments = previewMesh ? 14 : 40;
                float r = radius * (mx ? .633f : type == E92 ? .702f : mid ? .792f : .744f);
                auto ring = [&](float a, float depth, float rad) {
                    return v(depth, rad * sinf(a), rad * cosf(a));
                };
                m.rod(-X * .257f, -X * .022f, radius, rubber, 7, segments);
                m.rod(-X * .025f, X * .006f, radius, rubber, 7, segments, radius * .927f);
                m.rod(X * .006f, X * .012f, r * .997f, carbon, 5, segments);
                m.rod(X * .012f, X * .014f, r * .947f, black, 13, segments);
                m.rod(X * .014f, X * .016f, r * .794f, rgb(0x41464c), 13, segments);
                m.box(v(.019, .025, -r * .647), v(.018, .148, .066), mx ? black : rgb(0xeb3424), 3);
                static constexpr int spokes[CarCount] = {10, 5, 5,  10, 5, 5, 10, 6, 5,
                                                         10, 5, 10, 8,  5, 8, 8,  5};
                const int n = previewMesh ? 5 : spokes[type];
                float rot = angle + (end < 0 ? spin : 0);
                if (!previewMesh) {
                    for (int j = 0; j < 48; j++) {
                        float a = j * kPi / 24, b = (j + 1) * kPi / 24;
                        m.quad(ring(a, .022, r * .989), ring(b, .022, r * .989), ring(b, .023, r * .945),
                               ring(a, .023, r * .945), mx ? chrome : rgb(0x85878b), 5);
                        auto disc = [&](float a, float f) {
                            m.vert(ring(a, .017, r * f), X, v(f * cosf(a - rot), f * sinf(a - rot), 0), 31);
                        };
                        disc(a, .25);
                        disc(b, .25);
                        disc(b, .787);
                        disc(b, .787);
                        disc(a, .787);
                        disc(a, .25);
                    }
                    for (int j = 0; j < 5; j++) {
                        V lug = ring(j * 2 * kPi / 5 + rot, .0485f, r * .185f);
                        m.rod(lug, lug + X * .006f, .0095f, chrome, 5, 6);
                    }
                }
                for (int j = 0; j < n; j++) {
                    float a = j * 2 * kPi / n + rot;
                    C tint = mx || type == E92 || type == F82 || type == F8 ? chrome
                             : type == RS || type == M4 || type == M720     ? rgb(0x494949)
                                                                            : rgb(0x77797d);
                    float split = type == GTR || type == GR86 || mx ? 0.f
                                  : type == E92                     ? .087f
                                  : n == 5                          ? .183f
                                                                    : .096f;
                    float rootWidth = n == 5 ? .033f : .019f;
                    float sweep = type == M720 || type == P1 || lam || type == F82 ? .135f : 0;
                    V root = ring(a, .041, r * .19f),
                      mid = ring(a + sweep * .35f, .038, r * (mx ? .77f : .57f));
                    m.rod(root, mid, rootWidth, tint, 5, 6, rootWidth * .7f);
                    for (float b : {-1.f, 1.f}) {
                        if (split == 0 && b > 0)
                            continue;
                        float outer = a + b * split + sweep;
                        m.rod(mid, ring(outer, .024, r * .978f), split == 0 ? .018 : .013, tint, 5, 6, .009);
                        if (!previewMesh)
                            m.rod(mid + X * .011, ring(outer, .033, r * .958f), .003f, chrome, 5, 4);
                    }
                }
                m.rod(X * .014, X * .049, r * .233, carbon, 5, 18);
                m.rod(X * .048, X * .054, r * .143, rs ? rgb(0xbb3232) : silver, 5, 8);
            }
        m.frame(o, x, y, z);
    }
};
#include "Traffic.hpp"
void cockpitMesh(Mesh &m, Pose t, const Game &g) {
    // Cockpit coordinates relative to the driver's eye.
    m.frame(t.o, t.x, t.y, t.z);
    C trim = rgb(g.spec().paint);
    C dash = rgb(0x3e444a);
    m.box(v(.34, -.42, .749), v(2, .436, .59), dash, 23);
    surface(m, 22, 14, dash, 23, [&](float t, float h) {
        float a = h * 1.574;
        return v(-.66 + t * 2, -.202f - .067f * (1 - cosf(a)), .547f - .112f * sinf(a) + .142f * t * t);
    });
    for (float y : {-.221f, -.226f})
        for (int i = 0; i < 110; i++) {
            float t = i / 110.f;
            V p = v(-.66 + t * 2, y, .454f + .142f * t * t);
            m.rod(p, p + X * .012, .00084, rgb(0xb6bec1), 9, 4);
        }
    for (float x : {-.304f, .285f, .412f, .842f}) {
        V p = v(x, -.26, .411 + .048 * x * x);
        float size = g.car == 1 ? .053 : .048;
        m.rod(p + Z * .096, p, size, rubber, 23, 28);
        m.rod(p, p - Z * .006, size, chrome, 5, 32);
        m.rod(p, p - Z * .007, size * .88, black, 13, 32);
        for (int i = -3; i <= 3; i++) {
            V f = p + up * (i * size * .21) - Z * .009;
            V span = X * size * sqrtf(.74f - .0441f * i * i);
            m.rod(f - span, f + span, .0023, dash, 23, 5);
        }
        m.rod(p - up * .018 - Z * .011, p + up * .018 - Z * .011, .0036, silver, 5);
    }
    m.box(v(.34, -.315, .515), v(2, .012, .16), trim, 3);
    m.box(v(.34, -.414, .488), v(2, .17, .14), rubber, 23);
    m.box(v(.3, -.285, 1.325), v(1.91, .085, .76), trim, 3);
    for (float s : {-1.f, 1.f}) {
        m.rod(v(.34 + s * .68, .35, .183), v(.34 + s * .92, -.193, .894), .057, dash, 23, 18);
        m.box(v(.34 + s * .91, -.34, .17), v(.115, .31, 1.33), black);
    }
    if (g.car != 1)
        m.box(v(.34, .369, .137), v(2, .182, .343), black);
    m.blob(v(0, -.232, .514), v(.219, .12, .136), rubber, 23, 36, 16);
    for (int i = -1; i <= 1; i++) {
        V p = v(i * .114, -.178, .398 + abs(i) * .024);
        float r = i ? .047 : .065;
        m.rod(p + Z * .058, p, r, silver, 5, 32);
        m.rod(p, p - Z * .002, r * .934, black, 0, 32);
        for (int j = 0; j <= 20; j++) {
            float a = -2.32f + j * .232f;
            V d = v(sinf(a), cosf(a), 0);
            m.rod(p + d * r * .78 - Z * .004, p + d * r * .897 - Z * .004, .0014,
                  j > 17 ? rgb(0xff3333) : silver, 6, 4);
        }
        float a = -2.32f + 4.64f * (i ? sat(fabsf(g.speed) / g.spec().vmax) : sat(g.rpm / g.spec().redline));
        m.rod(p - Z * .007, p + v(sinf(a), cosf(a), 0) * r * .8f - Z * .007, .002, rgb(0xff3c28), 6);
    }
    // Rotate wheel, spokes, gloves and connected forearms together.
    float angle = -g.steer * 1.21f;
    V hub = v(0, -.21, .363), u = v(cosf(angle), sinf(angle), 0), d = v(-sinf(angle), cosf(angle), 0);
    auto point = [&](float a) { return hub + (u * cosf(a) + d * sinf(a)) * .148f; };
    for (int j = 0; j < 44; j++)
        m.rod(point(j * kPi / 22), point((j + 1) * kPi / 22), .0165, j == 11 ? trim : rgb(0x272c32),
              j == 11 ? 9 : 23, 14);
    for (float a : {0.f, kPi, -kPi / 2})
        m.rod(hub, point(a), .021, black, 5);
    m.rod(hub, hub - Z * .041, .062, rubber, 23, 40, .053);
    m.rod(hub - Z * .041, hub - Z * .043, .052, dash, 23, 40);
    m.rod(hub - Z * .043, hub - Z * .045, .024, chrome, 5, 28);
    m.rod(hub - Z * .045, hub - Z * .046, .022, black, 23, 28);
    m.rod(hub - Z * .046, hub - Z * .047, .014, trim, 9, 6);
    for (float s : {-1.f, 1.f}) {
        V center = hub + u * s * .091f - Z * .021;
        m.rod(center + Z * .01, center, .023, rubber, 23, 18);
        for (int i = -1; i <= 1; i++) {
            V p = center + d * (.011f * i);
            m.rod(p - u * .009, p + u * .009, .0035, i ? rgb(0x686e75) : trim, 9, 6);
        }
        V paddle = v(.112 * s, -.164, .385);
        m.rod(paddle - up * .025, paddle + up * .038, .012, chrome, 5, 10);
    }
    for (float s : {-1.f, 1.f}) {
        V hand = hub + u * s * .147f, dw = hand - up * .051 - Z * .052;
        m.rod(v(s * .232, -.384, .017), dw, .059, black, 0, 12, .041);
        m.rod(dw, dw + up * .017 + Z * .016, .042, trim, 9);
        m.rod(dw - up * .009 - Z * .01, dw - up * .003 - Z * .003, .043, silver, 9);
        m.blob(hand - Z * .015, v(.038, .053, .044), rgb(0x4d5967), 23, 24, 16);
        for (int j = 0; j < 3; j++) {
            V a = hand - Z * .057f + d * (j - 1) * .01;
            m.rod(a - u * .012, a + u * .012, .0025, silver, 9);
        }
        for (int i = 0; i < 4; i++)
            m.blob(hand + d * (i - .99f) * .016f + u * s * .013f + Z * .012, v(.019, .014, .023),
                   rgb(0x444f5c), 23, 15, 9);
        m.rod(hand - u * s * .021f - Z * .014, hand - u * s * .032 + d * .032, .016, rubber);
    }
}
