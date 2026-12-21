#pragma once
#include "Drive.hpp"
using C = V;
C rgb(int c) {
    return C{float(c >> 16 & 255), float(c >> 8 & 255), float(c & 255)} / 255.f;
}
V v(float x, float y, float z) {
    return {x, y, z};
}
const V X = {1, 0, 0}, Z = {0, 0, 1};
struct Vertex {
    V p;
    simd_half4 normal, paint;
    Vertex(V point, V n, V c, float mat)
        : p(point), normal{(_Float16)n.x, (_Float16)n.y, (_Float16)n.z, 0},
          paint{(_Float16)c.x, (_Float16)c.y, (_Float16)c.z, (_Float16)mat} {}
};
static_assert(sizeof(Vertex) == 32);
struct Mesh {
    vector<Vertex> verts;
    V origin = {}, ex = X, ey = up, ez = Z;
    void frame(V p = {}, V x = X, V y = up, V z = Z) {
        origin = p;
        ex = x;
        ey = y;
        ez = z;
    }
    V vec(V a) const { return ex * a.x + ey * a.y + ez * a.z; }
    V tr(V a) const { return origin + vec(a); }
    void vert(V a, V n, C col, float m) { verts.push_back({tr(a), vec(n), col, m}); }
    void tri(V a, V b, V c, C col, float m = 0) {
        V n = unit(simd_cross(b - a, c - a));
        vert(a, n, col, m);
        vert(b, n, col, m);
        vert(c, n, col, m);
    }
    void quad(V a, V b, V c, V d, C col, float m = 0) {
        V n = unit(simd_cross(b - a, d - a));
        vert(a, n, col, m);
        vert(b, n, col, m);
        vert(c, n, col, m);
        vert(c, n, col, m);
        vert(d, n, col, m);
        vert(a, n, col, m);
    }
    void box(V p, V size, C col, float m = 0) {
        V a = p - size * .5f, b = p + size * .5f;
        V i = X * size.x, j = up * size.y, k = Z * size.z;
        quad(a, a + j, a + i + j, a + i, col, m);
        quad(b, b - i, b - i - j, b - j, col, m);
        quad(a, a + k, a + k + j, a + j, col, m);
        quad(b, b - j, b - k - j, b - k, col, m);
        quad(a, a + i, a + i + k, a + k, col, m);
        quad(b, b - k, b - i - k, b - i, col, m);
    }
    void rod(V a, V b, float rad, C col, float m = 0, int sides = 6, float rad2 = -1) {
        V f = unit(b - a), x = unit(simd_cross(f, fabsf(f.y) > .9 ? X : up)), y = simd_cross(f, x);
        if (rad2 < 0)
            rad2 = rad;
        V prev = x;
        for (int j = 1; j <= sides; j++) {
            float t = j * 2 * kPi / sides;
            V next = x * cosf(t) + y * sinf(t);
            quad(a + prev * rad, a + next * rad, b + next * rad2, b + prev * rad2, col, m);
            if (rad2 > 0)
                tri(b, b + prev * rad2, b + next * rad2, col, m);
            prev = next;
        }
    }
    void blob(V p, V size, C col, float m = 0, int sides = 7, int layers = 4) {
        auto point = [&](float a, float b) {
            return p + v(cosf(a) * sinf(b), cosf(b), sinf(a) * sinf(b)) * size;
        };
        for (int i = 0; i < sides; i++)
            for (int j = 0; j < layers; j++) {
                float a = 2 * kPi * i / sides, b = kPi * j / layers, da = 2 * kPi / sides, db = kPi / layers;
                V q = point(a, b), r = point(a + da, b), s = point(a + da, b + db), t = point(a, b + db);
                if (j > 0)
                    tri(q, r, s, col, m);
                if (j < layers - 1)
                    tri(q, s, t, col, m);
            }
    }
};
#include "Localities.hpp"
struct Chunk {
    V mid;
    float radius;
    int first, n;
};
// One instance per plant. The renderer builds the leaf planes directly on the GPU.
struct Plant {
    simd_float4 base, shape;
};
struct Scenery {
    vector<Plant> plants;
    vector<Chunk> chunks;
    vector<Vertex> vertices;
    mt19937 seed{187};
    float randf(float lo = 0, float hi = 1) { return lo + (hi - lo) * (seed() / 4294967296.f); }
    static const int N = 64;
    P origin = {};
    vector<V> turbines;
    static constexpr float span = 140;
    vector<Mesh> bins = vector<Mesh>(N * N);
    Mesh &bin(P p) {
        p -= origin;
        return bins[clamp(int(p.x / span + N * .5f), 0, N - 1) +
                    N * clamp(int(p.y / span + N * .5f), 0, N - 1)];
    }
    void plant(V p, int kind, float width, float height, float light, float angle) {
        plants.push_back({{p.x, p.y, p.z, (float)kind}, {width, height, light, angle}});
    }
    void tree(Mesh &m, V p, float h, bool palm, bool conifer) {
        int kind = palm ? 3 : conifer ? 1 : (randf() > .52 ? 2 : 0);
        float width = (conifer ? .78f : palm ? .77f : 1.06f) * h * randf(.83, 1.19);
        plant(p - up * .34f, kind, width, h, randf(.75, 1.14), randf(0, 2 * kPi));
        if (h > 7 && !palm) {
            float radius = h * (conifer ? .021f : .024f);
            m.rod(p - up * .44f, p + up * h * .392f, radius, rgb(0x756758), 10, 6, radius * .64f);
        }
    }
    void retainingWall(Mesh &m, const Road &road, int i, float sign) {
        float w = road.w + 1.13f;
        auto wallAt = [&](int j, float z) {
            int k = road.ix(j);
            float t = k * road.step;
            float h = 5.45f + 1.53f * cosf(t * .035f);
            P normal = side(road.tan[k]) * sign;
            return ground(road.pts[k] + normal * (w + z * 1.27f), z * h - .12f);
        };
        V a = wallAt(i, 0), b = wallAt(i + 1, 0), c = wallAt(i + 1, 1), d = wallAt(i, 1);
        // Store metric wall coordinates with the vertices for the block relief shader.
        V n = unit(simd_cross(b - a, d - a));
        auto vert = [&](V p, float x, float z) { m.vert(p, n, v(x, z, 0), 11); };
        float start = i % 24 * road.step;
        float end = start + road.step;
        vert(a, start, 0);
        vert(b, end, 0);
        vert(c, end, c.y - b.y);
        vert(c, end, c.y - b.y);
        vert(d, start, d.y - a.y);
        vert(a, start, 0);
        m.rod(d, c, .14, rgb(0x89857a), 10, 5);
        m.rod(d, d + up * .98, .042, rgb(0x646467), 5, 4);
        for (float y : {.32f, .64f, .99f})
            m.rod(d + up * y, c + up * y, .022, rgb(0x545453), 5, 3);
        if (i % 2 == 0)
            tree(m, d + v3(side(road.tan[i])) * sign * 3 - up * 3, randf(10, 19), false, randf() > .61f);
    }
#include "CourseScenery.hpp"
#include "Tunnels.hpp"
    void build(World &world, int track = -1) {
        if (track >= RouteCount)
            buildCircuit(world, track);
        else {
            for (int x = -3850; x < 2520; x += 14)
                for (int z = -3850; z < 3850; z += 14) {
                    // Subdivide along the steep coastal ledge.
                    int step = x > 1450 ? 7 : 14;
                    for (int u = x; u < x + 14; u += step)
                        for (int w = z; w < z + 14; w += step) {
                            P a = {float(u), float(w)}, i = {float(step), 0}, j = {0, float(step)};
                            if (shoreDistance(a) < -95)
                                continue;
                            auto g = [](P a) { return ground(a, -.29f); };
                            C col = rgb(0x827e49);
                            bin(a).tri(g(a), g(a + j), g(a + i), col, 2);
                            bin(a).tri(g(a + i), g(a + j), g(a + i + j), col, 2);
                        }
                }
            for (int r = 0; r < RouteCount; r++) {
                auto &road = world.roads[r];
                float w = road.w;
                world.rails[r].assign(road.count(), 0);
                for (int i = 0; i < road.count(); i++) {
                    int k = road.ix(i + 1);
                    P p = road.pts[i], f = road.tan[i], s = side(f);
                    Mesh &m = bin(p);
                    auto point = [&](int j, float x, float y) {
                        return ground(road.pts[j] + side(road.tan[j]) * x, y + .035f * r);
                    };
                    auto stripe = [&](float x, float width, C c, float h = .084, int mat = 0) {
                        m.quad(point(i, x - width / 2, h), point(k, x - width / 2, h),
                               point(k, x + width / 2, h), point(i, x + width / 2, h), c, mat);
                    };
                    stripe(0, 2 * w + 1.6, rgb(r == Outback ? 0xb56b43 : 0x8e8777), .012, 10);
                    // Local cross-road coordinate lets the shader add wheel paths and shoulder dirt.
                    auto asphalt = [&](int index, float offset, float along) {
                        V A = point(index, offset, .060);
                        V dx = point(index, offset + .4, .060) - A;
                        V dz = ground(xz(A) + road.tan[index] * .4f) - ground(xz(A));
                        m.vert(A, unit(simd_cross(dz, dx)), v(offset, along, w), r == Outback ? 22 : 1);
                    };
                    for (int j = 0; j < 4; j++) {
                        float u = -w + w * .5f * j, u1 = u + w * .5f;
                        float l = road.step * (i % 64), l1 = l + road.step;
                        asphalt(i, u, l);
                        asphalt(k, u, l1);
                        asphalt(k, u1, l1);
                        asphalt(k, u1, l1);
                        asphalt(i, u1, l);
                        asphalt(i, u, l);
                    }
                    Hit other = world.nearPoint(p, -1, r);
                    bool cross = other.dist < world.roads[other.r].w + w + 4;
                    if (r != Outback && other.dist > world.roads[other.r].w + 1)
                        for (float sign : {-1.f, 1.f}) {
                            C white = rgb(0xe2e1d9);
                            stripe(sign * (w - .7), .165, white, .087, 12);
                            if (r == Downs) {
                                if (i % 3 == 0 && sign > 0)
                                    stripe(0, .144, white, .085, 12);
                            } else
                                stripe(sign * (r == 0 ? .72f : .105f), .118, r == 0 ? rgb(0xedb563) : white,
                                       .085, 12);
                            if (r == City) {
                                if (i % 3 == 0)
                                    stripe(sign * w * .462f, .14f, white, .084, 12);
                                if (i % 53 == (sign < 0 ? 3 : 13) && !cross) {
                                    for (float x : {road.laneCenter(), road.laneCenter(true)}) {
                                        V center = point(i, x * sign, .091);
                                        m.frame(center, v3(s * -sign), up, v3(f * -sign));
                                        m.quad(v(-.125, 0, -1.69), v(.125, 0, -1.69), v(.125, 0, .42),
                                               v(-.125, 0, .42), white, 12);
                                        for (float a : {-1.f, 1.f})
                                            m.quad(v(0, .002, 1.45), v(a * .67, .002, -.013),
                                                   v(a * .116, .002, .34), v(0, .002, .34), white, 12);
                                        m.frame();
                                    }
                                }
                                if (i % 53 == (sign < 0 ? 7 : 9)) {
                                    V a = point(i, sign * .27, .09), b = point(i, sign * (w - .73f), .09);
                                    V along = v3(f) * .348;
                                    m.quad(a, b, b + along, a + along, white, 12);
                                }
                                if (i % 53 == 8)
                                    for (float dx = .34; dx < w - .7f; dx += .83)
                                        stripe(dx * sign, .46f, white, .092, 12);
                            }
                            if (r == 0) {
                                if (i % 3 == 0)
                                    stripe(sign * w * .468f, .165, white, .086, 12);
                                stripe(sign * 1.04, .105, white, .085, 12);
                                if (i % 16 < 12) {
                                    float sideX = sign * 1.08;
                                    V a = point(i, sideX, .086), b = point(k, sideX, .086);
                                    V mid = (a + b) * .5;
                                    V d = v3(f) * .19f;
                                    V near = point(i, sign * .07f, .086f) + v3(f) * .46f;
                                    m.quad(near - d, near + d, mid + d, mid - d, white, 12);
                                }
                                if (i % 34 == 14 || i % 34 == 17) {
                                    for (float x : {road.laneCenter(), road.laneCenter(true)}) {
                                        m.frame(ground(p + s * (x * sign), .097f), v3(s * sign), up,
                                                v3(f * -sign));
                                        m.quad(v(-.13, 0, -1.68), v(.13, 0, -1.68), v(.13, 0, .35),
                                               v(-.13, 0, .35), white, 12);
                                        m.tri(v(-.56, 0, .32), v(.56, 0, .32), v(0, 0, 1.63), white, 12);
                                        m.frame();
                                    }
                                }
                            }
                        }
                    auto bore = find_if(begin(tunnels), end(tunnels),
                                        [&](const Tunnel &b) { return b.contains(r, i * road.step); });
                    if (bore != end(tunnels)) {
                        world.rails[r][i] = 3;
                        tunnelSegment(m, road, i, k, *bore);
                        continue;
                    }
                    if (cross) {
                        auto &joining = world.roads[other.r];
                        P normal = side(joining.forward(other.d));
                        if (other.dist < road.step &&
                            simd_dot(p - other.pos, normal) * simd_dot(road.pts[k] - other.pos, normal) < 0) {
                            for (float sign : {-1.f, 1.f}) {
                                float d = road.step * (i + .5f) - sign * (r == Freeway ? 89.f
                                                                          : r == City  ? 37.f
                                                                                       : 61.f);
                                P drive = sign * road.forward(d);
                                P pos = road.at(d) - side(drive) * (w + 2.9f);
                                if (world.nearPoint(pos, -1, r).dist > 18 && shoreDistance(pos) > -13)
                                    intersectionSign(bin(pos), pos, drive, other.r);
                            }
                        }
                        continue;
                    }
                    for (float sign : {-1.f, 1.f}) {
                        float x = sign * (w + .55f);
                        // Signs are read from the left in either travel direction.
                        int way = sign < 0 ? 1 : -1;
                        int serial = i + (way < 0 ? 37 : 0);
                        float turn = road.curve[road.ix(i + way * 14)] * way;
                        bool approachBend =
                            fabsf(turn) > .008f && fabsf(road.curve[road.ix(i + way * 10)]) <= .008f;
                        int signID = -1;
                        if (approachBend && r != City && i % 4 != 0)
                            signID = turn < 0 ? 10 : 11;
                        else if (serial % (r == City ? 58 : 103) == (r == City ? 30 : 26))
                            signID = (int[]){9, 7, 6, 8, 8, 8}[r];
                        else if (r == City && serial % 23 == 7 && i % 5 != 1)
                            signID = 12;
                        else if (r != City && serial % 11 == 4 && other.dist > 40 && other.dist < 88 &&
                                 world.nearPoint(road.at(road.step * i + way * 54), -1, r).dist < 16)
                            signID = 13;
                        if (signID >= 0) {
                            V post = point(i, x + sign * (r == City ? .84f : 1.5f), .1f);
                            vergeSign(m, post, f * way, signID);
                            world.obstacles.push_back({xz(post), .052f});
                        }
                        bool wall = (r == 0 && sign == -1 && i * road.step > 1100 && i * road.step < 1550) ||
                                    (r == 1 && (i + int(sign) * 63 + 189) % 245 < 97);
                        if (wall) {
                            world.rails[r][i] |= sign > 0 ? 1 : 2;
                            retainingWall(m, road, i, sign);
                        }
                        bool coast = (r == Coast && shoreDistance(p) < 28);
                        bool barrier =
                            coast ? (sign > 0 && i % 168 < 105)
                                  : ((r == 0 || r == 1) && (i % 110 < 86 || wall || world.rails[r][i]));
                        if (barrier) {
                            world.rails[r][i] |= sign > 0 ? 1 : 2;
                            V a = point(i, x, .61), b = point(k, x, .61);
                            for (int j = 0; j < 4; j++) {
                                V u = v3(s) * sign * (j % 2 ? .062f : .0f) + up * (j * .074f);
                                V v2 = v3(s) * sign * (j % 2 ? .0f : .062f) + up * ((j + 1) * .074f);
                                m.quad(a + u, b + u, b + v2, a + v2, rgb(j % 2 ? 0xd5d1c8 : 0x9c9e9e), 5);
                            }
                            m.quad(a, b, b + v3(s) * .13f, a + v3(s) * .13f, rgb(0x687073));
                            m.box(a - up * .35f, v(.14, 1.18, .14), rgb(0x929793));
                            if (i % 5 == 0)
                                m.box(a + up * .27f, v(.115, .115, .115), rgb(0xffac35), 6);
                        } else if (r == City) {
                            // Close the alleys with a continuous paving strip. Use the next
                            // tangent on bends so adjacent strips share the same edge.
                            V a = point(i, x, .21), b = point(k, x, .21);
                            V edge = v3(s * sign), next = v3(side(road.tan[k]) * sign);
                            V ca = a - edge * .56f, cb = b - next * .56f;
                            m.quad(ca, cb, b + next * 7.4f, a + edge * 7.4f, rgb(0xa7a098), 34);
                            m.quad(ca, cb, cb - up * .25f, ca - up * .25f, rgb(0xc6bfb3), 10);
                            m.quad(ca + up * .006f, cb + up * .006f, cb + next * .26f + up * .006f,
                                   ca + edge * .26f + up * .006f, rgb(0xb0aaa2), 10);
                            if (i % 53 == 8) {
                                // Paired crossing beacons and tactile approach strips.
                                V base = a + edge * .32f;
                                world.obstacles.push_back({xz(base), .069f});
                                m.rod(base, base + up * 3.62, .062, rgb(0x4e5658), 5, 8);
                                for (int j = 0; j < 3; j++)
                                    m.rod(base + up * (j * .47 + .94), base + up * (j * .47 + 1.16), .067,
                                          rgb(0xf8f1dc), 0, 7);
                                m.rod(base + up * 3.35, base + up * 3.45, .198, rgb(0x222423), 13, 10);
                                m.blob(base + up * 3.61, v(.182, .204, .182), rgb(0xf8a322), 9, 10, 5);
                                m.quad(ca + edge * .22f + up * .02, cb + next * .22f + up * .02,
                                       cb + next * 1.08f + up * .02, ca + edge * 1.08f + up * .02,
                                       rgb(0xdea847), 10);
                            }
                            if (i % 8 == 0) {
                                V bottom = a + edge * .75f;
                                world.obstacles.push_back({xz(bottom), .097f});
                                C post = rgb(0x4a5254);
                                m.rod(bottom, bottom + up * 6.55, .081, post, 5, 8, .056);
                                m.rod(bottom, bottom + up * .74, .14, post, 5, 8, .107);
                                m.rod(bottom + up * 6.53, bottom + up * 6.83 - edge * 2.16, .065, post, 5, 6);
                                m.box(bottom + up * 6.83 - edge * 2.16, v(.69, .16, .55), post, 5);
                                m.box(bottom + up * 6.747 - edge * 2.16, v(.5, .033, .42), rgb(0xeee5c7), 9);
                            }
                            if (i % 4 == 2) {
                                P at = p + s * sign * (road.w + 11);
                                if (world.nearPoint(at, -1, r).dist > 23 && fabsf(at.x) > 38) {
                                    cityBuilding(m, ground(at), s * (-sign), randf(10.6, 13.7),
                                                 3.2f * (2 + int(randf(0, 6))), i / 4 + (sign < 0 ? 7 : 0));
                                    world.obstacles.push_back({at, 6.7});
                                }
                            }
                            int segment = (i + (sign < 0 ? 13 : 0)) % 41;
                            if (i % 5 == 1) {
                                V at = a + edge * 1.28;
                                bool palm = (segment < 12 || (i / 61) % 3 == 1);
                                // Vary the canopy along the boulevard without moving other scenery.
                                float h = randf(9.3, 14.2);
                                float span = randf(.83, 1.19);
                                plant(at - up * .33f, palm ? 3 : ((i / 5) % 2) * 2,
                                      h * span * (palm ? .77f : .93f), h, randf(.78, 1.13),
                                      randf(0, 2 * kPi));
                                m.rod(at - up * .04, at + up * .09, .8, rgb(0x49483e), 10, 10);
                                world.obstacles.push_back({xz(at), .23});
                            }
                            if (segment % 11 < 5 && i % 53 != 8) {
                                world.rails[r][i] |= sign > 0 ? 1 : 2;
                                // Coastal planting beds with dense shrubs on both sides.
                                V mid = (a + b) * .5f + edge * .46f;
                                m.frame(mid, v3(s), up, v3(f));
                                m.box(v(0, .173, 0), v(1.1, .344, road.step - .046), rgb(0x88847c), 10);
                                m.box(v(0, .341, 0), v(.96, .066, road.step - .14), rgb(0x423d32), 10);
                                for (int n = -2; n <= 2; n++)
                                    for (float side : {-.19f, .19f}) {
                                        V base = m.tr(v(side, .256, n * .186f * road.step));
                                        plant(base, 6, 2.24, .77 + .11 * sinf(i + 3 * n + side),
                                              .68 + .17 * cosf(i + n), heading(f) + kPi * .5f + side);
                                    }
                                m.frame();
                            } else if (segment % 11 < 9 && i % 53 != 8) {
                                world.rails[r][i] |= sign > 0 ? 1 : 2;
                                C finish = rgb(0x303a3b);
                                V left = ca + edge * .31f, right = cb + next * .31f;
                                for (float y : {.29f, .87f})
                                    m.rod(left + up * y, right + up * y, .035, finish, 5, 5);
                                for (float k : {0.f, .5f, 1.f}) {
                                    V base = left + (right - left) * k;
                                    m.rod(base, base + up * .93, .046, finish, 5, 6);
                                }
                            } else if (segment == 9 || segment == 31) {
                                world.obstacles.push_back({xz(a + edge * 1.7f), .463f});
                                m.frame(a + edge * 1.7, v3(s), up, v3(f));
                                m.box(v(0, .61, 0), v(.728, 1.24, 1.125), rgb(0x536661), 10);
                                m.box(v(0, 1.235, 0), v(.79, .109, 1.16), rgb(0x424b4c));
                                for (int k = 0; k < 5; k++)
                                    m.box(v(-sign * .37, .948 - .063 * k, -.214), v(.038, .023, .384),
                                          rgb(0x333633));
                                m.frame();
                            }
                        } else if (r == Downs) {
                            V a = point(i, x + sign * 2, 0), b = point(k, x + sign * 2, 0);
                            m.box(a + up * .422, v(.157, 1.7, .157), rgb(0x745740), 10);
                            for (float h : {.5f, 1.08f})
                                m.rod(a + up * h, b + up * h, .034, rgb(0x574b3b), 0, 3);
                        } else if (i % 4 == 0) {
                            V a = point(i, x, .52);
                            m.box(a, v(.14, 1.4, .14), rgb(0xe6e4d7));
                            m.box(a + up * .51f, v(.16, .14, .16), rgb(0xf0a22c));
                        }
                        if ((r == Freeway || r == Highlands) && i % 10 == 0 && sign == -1) {
                            V a = point(i, x - 2.1, 0);
                            int l = i;
                            do {
                                l = l + 10 >= road.count() ? 0 : l + 10;
                                Hit nearby = world.nearPoint(road.pts[l], -1, r);
                                if (nearby.dist >= world.roads[nearby.r].w + w + 4)
                                    break;
                            } while (l != i);
                            V b = point(l, x - 2.1, 0);
                            world.obstacles.push_back({xz(a), .165});
                            m.rod(a - up, a + up * 12, .16, rgb(0x535150), 0, 6, .12);
                            m.rod(a + up * 11 - v3(s) * 1.5f, a + up * 11 + v3(s) * 1.5f, .105,
                                  rgb(0x474748));
                            for (int h = -1; h <= 1; h++) {
                                V e = a + up * 11.35f + v3(s) * h * 1.25f,
                                  g = b + up * 11.35f + v3(side(road.tan[l])) * h * 1.25f;
                                m.rod(e - up * .35f, e, .059, rgb(0x474748));
                                V mid = (e + g) * .5f - up * .6f;
                                m.rod(e, mid, .032, rgb(0x20232a), 0, 3);
                                m.rod(mid, g, .032, rgb(0x20232a), 0, 3);
                            }
                        }
                        if (r == Outback && i % 11 == 0 && sign < 0) {
                            P loc = p + s * sign * randf(18, 44);
                            if (world.nearPoint(loc, -1, r).dist > 21) {
                                sandstone(m, ground(loc, -2), randf(6, 12), randf(6, 19), randf(-30, 30),
                                          false);
                                world.obstacles.push_back({loc, 8});
                            }
                        }
                        if (r == Freeway && i % 103 == 29 && sign == 1) {
                            V a = point(i, x + 1, 0);
                            m.rod(a, a + up * 6, .14, rgb(0x656964));
                            m.frame(a, v3(s), up, v3(f));
                            m.box(v(-1, 5, 0), v(5, 2.4, .2), rgb(0x007868));
                            for (float t : {-2.f, 0.f}) {
                                m.box(v(t, 4.99, -.13), v(.16, 1.48, .03), rgb(0xffffff));
                                m.tri(v(t - .48, 5.26, -.16), v(t, 5.84, -.16), v(t + .48, 5.26, -.16),
                                      rgb(0xffffff));
                            }
                            m.frame();
                        }
                    }
                }
            }
            // Vary density and species by climate, with open grassland in the south.
            for (int i = 0; i < 61500; i++) {
                P p = {randf(-3510, 2170), randf(-3480, 3400)};
                float inland = shoreDistance(p);
                if (inland < 80)
                    continue;
                Hit a = world.nearPoint(p);
                if (a.dist < world.roads[a.r].w + 6)
                    continue;
                if (a.r == City && a.dist < 218) {
                    if (i % 4 == 0 && a.dist > 41 && fabsf(p.x) > 44) {
                        cityBuilding(bin(p), ground(p), P{0, 1}, randf(16, 25), randf(20, 81), i);
                        world.obstacles.push_back({p, 11});
                    }
                    continue;
                }
                if ((p.x < -1780 || p.y < -1980) && randf() > .135)
                    continue;
                if (a.r != Highlands && sinf(p.x * .016f) + cosf(p.y * .021f) < .03f)
                    continue;
                world.obstacles.push_back({p, .23f});
                tree(bin(p), ground(p), randf(7, 20), false, randf() < (a.r == Highlands ? .4 : .13));
            }
            for (int r = 0; r < RouteCount; r++) {
                auto &road = world.roads[r];
                for (int i = 0; i < road.count(); i++) {
                    P p = road.pts[i], f = road.tan[i];
                    if (r == City || world.nearPoint(p, -1, r).dist < road.w + 15)
                        continue;
                    auto &m = bin(p);
                    for (float s : {-1.f, 1.f}) {
                        P sideDir = side(f) * s;
                        bool ocean = r == Coast && shoreDistance(p) < 34;
                        bool forest = r == Highlands ||
                                      ((r == Freeway || r == Coast) && sinf(i * .062f + s * 3.8f) > .35);
                        bool gum = forest || (r == Outback && i % 21 == 1) || (r == Downs && i % 29 == 3);
                        if (ocean)
                            gum = s < 0 && i % 4 == 0;
                        if (gum && i % 2 == 0) {
                            P at = p + sideDir * (road.w + randf(5.2, 12));
                            if (world.nearPoint(at, -1, r).dist > 15) {
                                tree(m, ground(at), randf(9, 18), ocean && i % 9 == 0,
                                     randf() < (ocean ? .19 : .3));
                                world.obstacles.push_back({at, .25});
                            }
                        }
                        for (int j = 0; j < (r == Outback ? 1 : 3); j++) {
                            P at = p + f * randf(0, 4) + sideDir * (road.w + randf(.95, 4.3));
                            float h = randf(.36, 1.06);
                            int kind = r >= Outback ? 7 : randf() < .5 ? 4 : randf() < .62 ? 5 : 7;
                            plant(ground(at, -.35), kind, randf(2.2, 5), h, randf(.72, 1.08),
                                  heading(f) + randf(-.7, .7));
                        }
                        if ((forest || randf() < .1) && !(ocean && s > 0)) {
                            P at = p + sideDir * (road.w + randf(3, 8));
                            plant(ground(at, -.38), 6, randf(4, 9), randf(1.1, 3.1), randf(.68, .92),
                                  heading(f));
                        }
                    }
                }
            }
            // Dry scrub is scattered across the plains, denser at the red dirt road.
            for (int i = 0; i < 11800; i++) {
                P p = {randf(-3550, -1690), randf(-1500, 2290)};
                if (world.nearPoint(p).dist < 12)
                    continue;
                plant(ground(p, -.31), i % 3 ? 7 : 6, randf(2.2, 6), randf(.56, 1.87), randf(.75, 1.05),
                      randf(0, 6.28));
            }
            auto &fields = world.roads[Downs];
            for (float d = 103; d < fields.length; d += 414) {
                P f = fields.forward(d);
                P center = fields.at(d) + side(f) * randf(39, 79);
                if (world.nearPoint(center).dist > 37 && center.y < -1580) {
                    farm(bin(center), ground(center), -side(f));
                    world.obstacles.push_back({center, 8});
                }
                for (int j = 0; j < 22; j++) {
                    P p = fields.at(d + randf(-95, 106)) - side(f) * randf(16, 85);
                    if (world.nearPoint(p).dist < 14)
                        continue;
                    V at = ground(p, .54), a = v3(f) * .691f;
                    auto &m = bin(p);
                    m.rod(at - a, at + a, .823, rgb(0xcaa25c), 10, 12);
                    for (float end : {-.6f, .6f})
                        m.rod(at + a * end, at + a * (end + .04f), .83, rgb(0x8c672f), 0, 12);
                }
            }
            // Limestone stacks, offshore sails and a chain of navigational lights.
            for (float z = -3270; z < 3520; z += randf(85, 161)) {
                P a = {coastLine(z) + randf(98, 254), z};
                sandstone(bin(a), v3(a, -4), randf(9, 26), randf(17, 46), randf(0, 34), true);
                if (randf() < .37)
                    cutter(bin(a), v3(a + P{113, 32}), randf(.85, 2.1));
            }
            for (float z : {173.f, 1440.f, -1480.f}) {
                P p = {coastLine(z) + 11, z};
                lighthouse(bin(p), ground(p));
                world.obstacles.push_back({p, 3.6f});
            }
            for (int j = 0; j < 17; j++) {
                P at = {-2620 + j * 202.f, -2930 + 264 * sinf(j * 1.33f)};
                auto h = world.nearPoint(at);
                if (h.dist < 48)
                    at.y -= 121;
                if (world.nearPoint(at).dist > 40) {
                    turbines.push_back(ground(at));
                    world.obstacles.push_back({at, 2.35});
                }
            }
            for (float z : {-1800.f, -1700.f, -1250.f, -1020.f}) {
                for (float x : {-260.f, -165.f, 275.f, 342.f}) {
                    P p = {x, z};
                    if (world.nearPoint(p).dist < 34)
                        continue;
                    cityBuilding(bin(p), ground(p), P{1, 0}, 26, randf(53, 119), int(fabsf(x)));
                    world.obstacles.push_back({p, 14});
                }
            }
            // Truss footbridge and roadside landmarks.
            for (int track = 0; track < 1; track++) {
                auto &r = world.roads[track];
                for (float d : {track == 0 ? 218.f : 365.f, r.length * .64f}) {
                    while (world.nearPoint(r.at(d), -1, track).dist < 48)
                        d += 18;
                    P f = r.forward(d), p = r.at(d);
                    auto &m = bin(p);
                    m.frame(ground(p), v3(side(f)), up, v3(f));
                    float w = r.w + 2.1f;
                    for (float sign : {-1.f, 1.f})
                        world.obstacles.push_back({p + side(f) * sign * w, 1.19f});
                    {
                        C stone = rgb(0xb9b8ad), rail = rgb(0x598788);
                        for (float s : {1.f, -1.f}) {
                            for (int j = 0; j < 21; j++) {
                                float h = 7.11f - j * .327f;
                                m.box(v((w + 7.2) * s, h - .19, j * .44), v(1.81, .38, .49), stone);
                                if (j % 4 == 0)
                                    m.rod(v((w + 7.85) * s, h, j * .44), v((w + 7.85) * s, h + 1, j * .44),
                                          .05, rail);
                            }
                            m.rod(v((w + 7.85) * s, 8.14, 0), v((w + 7.85) * s, 1.19, 9.15), .08, rail);
                            m.box(v(w * s, 3, 0), v(1.23, 9, 3.4), stone);
                            m.box(v(w * s, 5.8, 0), v(2.94, .81, 3.4), stone);
                            m.box(v(0, 8.24, 1.48 * s), v(2 * w + 16, .12, .12), rail);
                            m.box(v(0, 7.64, 1.48 * s), v(2 * w + 16, .06, .06), rail);
                            for (float x = -w - 8; x < w + 8; x += .52)
                                m.box(v(x, 7.64, 1.48 * s), v(.06, 1.3, .06), rail);
                        }
                        m.box(v(0, 6.73, 0), v(2 * w + 16, .82, 3.2), stone);
                        m.box(v(0, 6.19, 0), v(2 * w + 16, .3, 3.24), rail);
                        m.box(v(0, 6.94, -1.65), v(9, 1.91, .18), rgb(0x06543f));
                        roadFace(m, v(0, 6.94, -1.747), 8.97, 1.89, Freeway);
                        for (float x : {-3.36f, 0.f, 3.36f}) {
                            m.rod(v(x, 7.91, -1.61), v(x, 8.21, -2.3), .037, rgb(0x485456), 5);
                            m.box(v(x, 8.22, -2.24), v(.69, .148, .23), rgb(0x51585a), 5);
                            m.box(v(x, 8.14, -2.24), v(.61, .029, .18), rgb(0xf8f4d3), 9);
                        }
                    }
                    m.frame();
                }
            }
        }
        for (auto &m : bins)
            if (!m.verts.empty()) {
                V lo = m.verts[0].p, hi = lo;
                for (auto &t : m.verts) {
                    lo = simd_min(lo, t.p);
                    hi = simd_max(hi, t.p);
                }
                chunks.push_back(
                    {(lo + hi) * .5f, simd_length(hi - lo) * .5f, (int)vertices.size(), (int)m.verts.size()});
            }
        vector<Vertex> out;
        out.reserve(
            accumulate(chunks.begin(), chunks.end(), 0ul, [](size_t sum, Chunk a) { return sum + a.n; }));

        int i = 0;
        for (auto &m : bins)
            if (!m.verts.empty()) {
                chunks[i++].first = out.size();
                out.insert(out.end(), m.verts.begin(), m.verts.end());
                vector<Vertex>().swap(m.verts);
            }
        vertices.swap(out);
    }
};
