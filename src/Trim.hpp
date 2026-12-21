// Part of Coachwork. Dimensions are in metres except for panel coordinates
// that are expressed as fractions of the actual panel width.
void sideInlet(Mesh &m, float s) {
    // Side blade and cooling ducts between the door and the rear wheel.
    // Both lips follow the local section through the rear haunch.
    struct Duct {
        float low, high, base, top, slope, curve;
    };
    static constexpr Duct ducts[CarCount] = {{},
                                             {},
                                             {.228, .635, .423, .133, .019, .046},
                                             {},
                                             {},
                                             {},
                                             {},
                                             {},
                                             {.289, .758, .04, .639, .018, -.04},
                                             {.263, .83, .264, .32, .009, .017},
                                             {.394, .805, .266, .439, .014, .167},
                                             {.463, .814, .782, .413, .075, .177},
                                             {.284, .837, .731, .344, .026, .191},
                                             {.238, .714, .255, .721, .033, -.103},
                                             {.204, .818, .654, .26, .015, .06},
                                             {},
                                             {}};
    auto d = ducts[type];
    bool blade = type == R8 || type == Chiron, scoop = type == M720 || type == P1;
    auto intake = [&](float u, float t) {
        float z = -axle + .458f + d.slope * t + u * mixf(d.base, d.top, t);
        float height = mixf(d.low, d.high, t);
        z += d.curve * sinf(t * kPi) * u;
        if (type == P1 || type == F8)
            height += .177f * u * u * (1 - t);
        if (type == M720)
            height += .191f * u * u * (1 - t) - .051f * u * t;
        if (lam)
            height += .137f * u * (1 - t);
        if (type == Stingray || type == LaFerrari)
            height += .079f * u * (1 - t);
        return flank(s, z, height, .009f);
    };
    surface(m, 18, 18, blade ? rgb(0x1b2027) : black, blade ? 13 : 15, intake);
    if (blade) {
        if (type == Chiron) {
            auto arc = [&](float t) {
                float a = kPi * t;
                float z = -.17f - .781f * sinf(a) + .278f * cosf(a);
                float y = .671f - .469f * cosf(a);
                V p = flank(s, z, y, .034f);
                p.x -= s * .184f * smooth((y - .821f) / .32f);
                return p;
            };
            piping(m, 48, .027f, chrome, 5, arc);
            piping(m, 24, .017f, chrome, 5,
                   [&](float u) { return flank(s, .118f + .611f * u, .202f, .026); });
        } else {
            surface(m, 14, 9, carbon, 13, [&](float t, float h) {
                float z = -.939f + .277f * t - .134f * h;
                return flank(s, z, .806f + h * (.18f + .122f * t), .03f) - X * (s * h * .147f);
            });
            piping(m, 19, .016f, paint, 3, [&](float t) { return intake(t, .887f) + X * (s * .019f); });
        }
    } else {
        C trim = type == Stingray || type == P1 ? carbon : paint;
        surface(m, 18, 6, trim, 3, [&](float t, float a) {
            V p = intake(1.f, t);
            return flank(s, p.z + a * .062f, p.y, .011f + .034f * sinf(kPi * a) * sinf(kPi * t));
        });
        piping(m, 18, .014f, trim, 3, [&](float t) { return intake(t, 1); });
        if (scoop || lam || type == F8) {
            piping(m, 22, .014f, paint, 3, [&](float t) { return intake(t, 0); });
            surface(m, 24, 7, carbon, 13, [&](float t, float h) {
                float y = .198f + (.028f + (scoop ? .148f : .071f) * t * t) * h;
                return flank(s, mixf(.77f, -axle + .435f, t), y, .023f);
            });
        }
    }
}
void chin(Mesh &m, float s) {
    // Inner and outer edges of each lower air intake, bottom to top.
    struct Intake {
        float lower, upper, outside, low, high, slash;
    };
    static constexpr Intake shapes[CarCount] = {
        {.492, .512, .941, .214, .495, .018},  {.59, .62, .79, .258, .372, .016},
        {.362, .591, .951, .151, .421, .043},  {.643, .752, .949, .216, .478, .021},
        {.519, .422, .917, .181, .423, -.029}, {.593, .762, .92, .226, .406, .035},
        {.454, .677, .961, .185, .463, .081},  {.492, .609, .911, .198, .437, -.012},
        {.327, .589, .953, .167, .396, .037},  {.641, .742, .93, .173, .421, .032},
        {.496, .704, .953, .171, .409, -.026}, {.426, .709, .938, .182, .418, .027},
        {.435, .586, .948, .187, .411, .049},  {.413, .617, .915, .155, .389, .044},
        {.334, .351, .916, .18, .422, .016},   {.522, .615, .926, .195, .421, .027},
        {.489, .638, .975, .172, .437, .046}};
    auto shape = shapes[type];
    auto duct = [&](float a, float b, float depth) {
        float inside = mixf(shape.lower, shape.upper, b);
        float x = mixf(inside, shape.outside - .033f * (1 - b), a);
        float y = mixf(shape.low, shape.high, b) + shape.slash * a * b;
        return tail(s * x, y, depth, true);
    };
    if (mx) {
        V lamp = tail(s * .691, .31, .035, true);
        m.blob(lamp, v(.075, .073, .036), black, 13, 18, 9);
        m.blob(lamp + Z * .026, v(.044, .041, .024), chrome, 5, 18, 9);
        return;
    }
    surface(m, 16, 7, black, 15, [&](float a, float b) { return duct(a, b, .021); });
    if (type == E92 || type == R8 || type == Chiron || rs || type == GTR) {
        int n = type == R8 ? 4 : 3;
        for (int j = 1; j <= n; j++) {
            float h = j / (n + 1.f);
            piping(m, 12, .011f, rubber, 5, [&](float a) { return duct(a, h, .04); });
        }
    } else {
        piping(m, 12, .016f, carbon, 13, [&](float t) { return duct(0, t, .032f); });
        piping(m, 12, .016f, carbon, 13, [&](float t) { return duct(t, 1, .032f); });
    }
    if (rs || lam || mid || type == E92 || type == F82 || type == Mustang) {
        float span = type == Chiron ? 0 : mid ? shape.lower - .043f : .409f;
        if (span > 0) {
            surface(m, 20, 7, black, 15, [&](float a, float t) {
                float x = a * (span + (mid ? .064f : rs ? .029f : -.063f) * t);
                return tail(s * x, mixf(base + .041f, rs ? .423f : mid ? .324f : .375f, t), .023f, true);
            });
        }
    }
    auto lip = [&](float a, float t) {
        float rise = mid ? .043f : .021f;
        float y = base - .029f + rise * smooth((a - .53f) / .363f);
        return tail(s * a * .987f, y, .015f + t * (mid ? .084f : .052f), true);
    };
    surface(m, 24, 4, carbon, 13, lip);
    piping(m, 24, .012f, carbon, 13, [&](float a) { return lip(a, 1); });
    if (type == F82 || type == M4 || lam || type == LaFerrari || type == Stingray)
        piping(m, 12, .025f, paint, 3, [&](float t) { return duct(0, t, .048f); });
}
void noseDetails(Mesh &m, float s) {
    C white = rgb(0xe4f4ff);
    chin(m, s);
    // Follow the hood over the front edge so the upper lamp returns never
    // project above the low noses of the sports cars.
    auto point = [&](float x, float y, float z) {
        float seam = belt(front);
        if (y <= seam)
            return tail(s * x, y, z, true);
        float run = (y - seam) * 1.54f;
        float u = smooth(run / .047f);
        return deck(s * x, 1.f - run / (back + front)) + (Z * (1 - u) + up * u) * (.62f * z);
    };
    auto grille = [&](float center, float h, float lower, float upper, float bottom, float top, int trim) {
        auto edge = [&](float t, float a, float offset) {
            float half = mixf(lower, upper, a) * (.887f + .113f * sin(kPi * a));
            return point(center + half * t, mixf(bottom, top, a) + h * (1 - t * t), offset);
        };
        surface(m, 26, 8, black, 15, [&](float t, float u) { return edge(t * 2 - 1, u, .046); });
        for (float b : {0.f, 1.f}) {
            piping(m, 22, .009, rgb(trim), 5, [&](float t) { return edge(t * 2 - 1, b, .055); });
            piping(m, 12, .009, rgb(trim), 5, [&](float t) { return edge(2 * b - 1, t, .055); });
        }
    };
    if (s > 0) {
        switch (type) {
        case Miata:
            grille(0, .028, .386, .427, .211, .383, 0x211f20);
            break;
        case GR86:
            grille(0, .025, .524, .443, .19, .499, 0x232226);
            break;
        case Supra:
            grille(0, .02, .437, .289, .18, .409, 0x242529);
            break;
        case Mustang:
            grille(0, .019, .451, .582, .408, .704, 0x313135);
            break;
        case GTR:
            grille(0, .022, .37, .531, .221, .615, 0x6c747b);
            break;
        case R8:
            grille(0, .016, .541, .658, .191, .562, 0x262831);
            break;
        case Chiron: {
            auto edge = [&](float a, float t, float offset) {
                float x = cosf(a), y = sinf(a);
                return point(.257f * t * x, .412f + (.302f * y + .048f * max(0.f, y)) * t, offset);
            };
            surface(m, 44, 8, black, 15, [&](float a, float t) { return edge(a * 2 * kPi, t, .054); });
            piping(m, 64, .019, chrome, 5, [&](float a) { return edge(a * 2 * kPi, 1, .067); });
            break;
        }
        default:
            break;
        }
    }
    if (type == M4) {
        grille(.207f, .019, .193f, .176f, .177f, .752f, 0x9a2534);
        for (int j = 0; j < 9; ++j) {
            float y = .237f + j * .056f;
            piping(m, 14, .011, carbon, 5, [&](float a) { return point(.033f + a * .34f, y, .06); });
        }
    }
    if (type == RS || type == M4 || type == GTR || type == Mustang || type == F8 || type == P1 ||
        type == LaFerrari) {
        float x = (type == P1 || type == LaFerrari) ? .436f : .327f;
        float span = type == Mustang ? .132f : type == GTR ? .107f : .225f;
        float start = type == GTR ? .754f : .792f;
        auto vent = [&](float a, float t) {
            return deck(s * (x + (2 * a - 1) * span * (.44f + .51f * t)), start + .133f * t) + up * .009f;
        };
        surface(m, 16, 14, carbon, 15, vent);
        for (int j = 0; j < 4; j++)
            piping(m, 8, .008f, rubber, 13, [&](float a) { return vent(a, .26f + .19f * j) + up * .008f; });
    }
    if (type == E92 || type == F82 || rs)
        return;
    if (mx) {
        auto almond = [&](float a, float r, float z) {
            float x = .727f + .23f * cosf(a) * r;
            return point(x, .535f + .097f * sinf(a) * r + .11f * (x - .61f), z);
        };
        surface(m, 32, 6, glass, 4, [&](float a, float r) { return almond(2 * kPi * a, r, .033f); });
        piping(m, 36, .011f, black, 13, [&](float t) { return almond(2 * kPi * t, 1, .045f); });
        for (float x : {.633f, .796f})
            m.blob(point(x, .55f, .055f), v(.063, .061, .038), chrome, 5, 14, 8);
        m.blob(point(.876f, .545f, .064f), v(.035, .044, .031), rgb(0xeb9119), 6, 10, 6);
        return;
    }
    struct Lamp {
        float start, end, low, rake, height, sweep;
    };
    static constexpr Lamp lamps[CarCount] = {{},
                                             {},
                                             {.48, .923, .523, .101, .059, .027},
                                             {.505, .929, .532, .126, .099, .033},
                                             {.39, .957, .506, .128, .061, .058},
                                             {.494, .954, .544, .094, .084, .013},
                                             {.474, .949, .593, .072, .068, .026},
                                             {.522, .908, .521, .219, .082, .051},
                                             {.505, .949, .502, .133, .064, .036},
                                             {.601, .959, .508, .07, .065, .021},
                                             {.586, .945, .484, .136, .067, .049},
                                             {.473, .957, .471, .132, .132, .075},
                                             {.478, .947, .455, .157, .11, .091},
                                             {.567, .925, .488, .147, .088, .052},
                                             {.441, .956, .509, .047, .054, .016},
                                             {},
                                             {}};
    auto light = lamps[type];
    auto lamp = [&](float t, float u, float depth) {
        float x = mixf(light.start, light.end, t);
        float h = light.low + light.rake * t + light.sweep * sinf(t * kPi);
        float rise = type == Chiron || type == Mustang ? .91f : .4f + .61f * sinf(kPi * t);
        return point(x, h + u * light.height * rise, depth);
    };
    surface(m, 30, 8, rgb(0x0e141e), 4, [&](float t, float a) { return lamp(t, a * 2 - 1, .033); });
    piping(m, 28, .0095, black, 13, [&](float t) { return lamp(t, 1, .046); });
    piping(m, 28, .0095, black, 13, [&](float t) { return lamp(t, -1, .046); });
    if (type == Chiron) {
        for (int i = 0; i < 4; i++) {
            float start = .044f + i * .239f;
            surface(m, 8, 3, white, 6,
                    [&](float t, float u) { return lamp(start + t * .176f, u * 1.04f - .52f, .05f); });
        }
    } else if (lam) {
        for (float a : {-1.f, 1.f})
            piping(m, 20, .011, white, 6,
                   [&](float t) { return lamp(.47f + .455f * t, a * .75f * t, .055); });
        piping(m, 16, .01, white, 6, [&](float t) { return lamp(.07f + .4f * t, .0f, .055); });
    } else if (type == M4) {
        for (float x : {.261f, .682f})
            for (float a : {-1.f, 1.f})
                piping(m, 8, .013, rgb(0xffdf52), 6,
                       [&](float t) { return lamp(x + t * a * .161f, -.6f + t * 1.3f, .06f); });
    } else {
        if (type == Mustang)
            for (int i = 0; i < 3; i++)
                piping(m, 6, .009, white, 6,
                       [&](float t) { return lamp(.57f + i * .125f + t * .09f, t * 1.23f - .56f, .058); });
        float p = type == M720 || type == P1 ? .74f : -.67f;
        piping(m, 32, .011, white, 6,
               [&](float t) { return lamp(.05f + .892f * t, p + .095f * sinf(t * kPi), .058); });
        int elements = type == Supra || type == F8 ? 6 : type == Mustang ? 1 : 2;
        for (int j = 0; j < elements; j++) {
            float t = .203f + j * .601f / elements;
            float radius = light.height * min(.62f, 1.49f / elements);
            m.blob(lamp(t, .036, .045), v(radius, radius * .86f, .032f), chrome, 5, 10, 6);
            m.blob(lamp(t, .02, .069), v(radius * .61f, radius * .58f, .019f), white, 6, 10, 6);
        }
    }
}
void bodyDetails(Mesh &m) {
    // Turn a narrow rear-panel strip into a metal model plate. The type
    // comes from the garage atlas, with a single original club mark.
    float y = rs                  ? .594f
              : mx                ? .456f
              : lam               ? .736f
              : type == P1        ? .734f
              : type == Chiron    ? .717f
              : type == LaFerrari ? .557f
                                  : .595f;
    float x = mx ? .5f : type == E92 || type == F82 || type == M4 ? .261f : 0;
    float width = (type == M4 || type == E92 || type == F82) ? .181f : lam ? .352f : .266f;
    if (!previewMesh) {
        auto badge = [&](float u, float a) {
            float t = x + width * (u - .5f);
            m.vert(tail(t, y + .054f * (a - .5f), .073), -Z, v(u, a, type), 30);
        };
        for (int j = 0; j < 8; j++) {
            float l = j / 8.f, r = l + .125f;
            badge(l, 0);
            badge(r, 0);
            badge(r, 1);
            badge(r, 1);
            badge(l, 1);
            badge(l, 0);
        }
    }
    for (float s : {-1.f, 1.f}) {
        // Trunk shut lines, bumper reflectors, and dark lower return.
        float rearSpan = mx ? .374f : mid ? .786f : rs ? .893f : .521f;
        piping(m, 18, .0037f, rubber, 13,
               [&](float a) { return deck(s * (rearSpan + .168f * a), .011f + .144f * a) + up * .005f; });
        if (!mid && !rs) {
            piping(m, 14, .0038f, carbon, 13, [&](float a) {
                float top = belt(-back);
                return tail(s * (.377f + .129f * smooth(a)), mixf(.521f, top, a), .021f);
            });
        }
        auto lower = [&](float t, float h) {
            float span = mx ? .71f : mid ? .974f : .951f;
            float y = base - .019f + h * (mid ? .196f : .148f) * (.85f + .18f * cosf(t * kPi * 2));
            return tail(s * t * span, y, .039f);
        };
        surface(m, 25, 6, carbon, 13, lower);
        piping(m, 32, .012, black, 13, [&](float a) { return lower(a, 1); });
        if (!mx) {
            piping(m, 24, .0044, black, 13,
                   [&](float t) { return deck(s * (.46f + .147f * t), .69f + .298f * t) + up * .006f; });
            float end = mid ? .51f : .644f;
            piping(m, 24, .0085f, paint, 3, [&](float t) {
                float z = mixf(-.74f, end, t);
                return flank(s, z, belt(z) - .125f + .045f * (1 - t), .006f);
            });
        }
        if (!previewMesh && s < 0 && type != P1 && type != LaFerrari) {
            float z = -axle - .14f;
            piping(m, 26, .0034, carbon, 13, [&](float t) {
                return flank(s, z + .09f * cosf(2 * kPi * t), belt(z) - .093f + .076f * sinf(2 * kPi * t),
                             .006f);
            });
        }
        if (type == M4 || type == F82 || type == E92) {
            m.rod(flank(s, .6, .262, .035), flank(s, -.728, .26, .027), .018f,
                  type == M4 ? rgb(0x912a22) : carbon, 13);
            V lower = flank(s, .56, belt(.56) - .04f, .007);
            V upper = v(s * (this->width + .095f), .997f, .528f);
            m.rod(lower + Z * .089f, upper, .018f, carbon, 13);
        }
        if (type == Supra) {
            surface(m, 8, 12, carbon, 15, [&](float u, float t) {
                float z = -.654f - .21f * (1 - t) + .114f * u * sinf(kPi * t);
                return flank(s, z, .26f + .429f * t, .018f);
            });
        }
        if (rs) {
            surface(m, 12, 5, carbon, 15, [&](float t, float u) {
                return flank(s, -axle - .21f + .18f * t, .688f + .089f * u, .008f);
            });
            for (int j = 0; j < 3; j++) {
                float z = -axle - .18f + .047f * j;
                m.rod(flank(s, z, .687, .011), flank(s, z + .016, .774, .011), .008, black, 5);
            }
        }
    }
}
