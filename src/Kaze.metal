#include <metal_stdlib>
using namespace metal;
struct Vertex {
    float3 p;
    half4 normal, paint;
};
struct Frame {
    float4x4 camera, shadow;
    float3 eye, right, up, front, sun, player, axis, drive, controls, quality, conditions;
};
struct SceneOut {
    float4 position [[position]];
    float3 p, n, c;
    float m [[flat]];
    float body [[flat]];
};
vertex float4 castShadow(uint idx [[vertex_id]], const device Vertex *v [[buffer(0)]],
                         constant Frame &f [[buffer(1)]]) {
    return f.shadow * float4(v[idx].p, 1);
}
vertex SceneOut geometry(uint idx [[vertex_id]], const device Vertex *v [[buffer(0)]],
                         constant Frame &f [[buffer(1)]]) {
    Vertex a = v[idx];
    return {f.camera * float4(a.p - f.eye, 1),
            a.p,
            float3(a.normal.xyz),
            float3(a.paint.xyz),
            float(a.paint.w),
            float(a.normal.w)};
}
struct Pose {
    float3 origin, right, up, forward;
    float4 livery, crush, wheels;
};
float3 turn(Pose t, float3 d) {
    return t.right * d.x + t.up * d.y + t.forward * d.z;
}
float3 deform(float3 p, float4 crush) {
    if (crush.z <= 0)
        return p;
    float2 impact = crush.xy * float2(.92, crush.w);
    float2 d = (p.xz - impact) * float2(.89, 1.15);
    float weight = (1 - smoothstep(.05, 1.35, dot(d, d))) * crush.z;
    p.xz -= crush.xy * weight * (.275 + .036 * sin(14 * p.x + 6 * p.z));
    p.y += weight * (.036 * sin(12 * p.x + 7 * p.y) + .068 * smoothstep(.32, .8, p.y));
    return p;
}
void spinWheel(thread Vertex &a, Pose t) {
    if (a.normal.w > -1.5h || t.wheels.w <= 0)
        return;
    float2 origin = float2(t.wheels.w, a.normal.w == -2.h ? t.wheels.z : -t.wheels.z);
    float2 v = a.p.yz - origin;
    float2 n = float2(a.normal.yz);
    a.p.yz = origin + t.wheels.x * v + t.wheels.y * float2(v.y, -v.x);
    a.normal.yz = half2(t.wheels.x * n + t.wheels.y * float2(n.y, -n.x));
}
vertex float4 modelCast(uint idx [[vertex_id]], uint inst [[instance_id]],
                        const device Vertex *v [[buffer(0)]], constant Frame &f [[buffer(1)]],
                        constant Pose *poses [[buffer(2)]]) {
    Pose t = poses[inst];
    Vertex a = v[idx];
    spinWheel(a, t);
    return f.shadow * float4(t.origin + turn(t, deform(a.p, t.crush)), 1);
}
vertex SceneOut modelGeometry(uint idx [[vertex_id]], uint inst [[instance_id]],
                              const device Vertex *v [[buffer(0)]], constant Frame &f [[buffer(1)]],
                              constant Pose *poses [[buffer(2)]]) {
    Pose t = poses[inst];
    Vertex a = v[idx];
    spinWheel(a, t);
    a.p = deform(a.p, t.crush);
    float3 p = t.origin + turn(t, a.p);
    if (t.livery.x > 0) {
        if (a.paint.w == 3.h)
            a.paint.xyz = half3(t.livery.xyz);
        a.normal.w = half(-t.livery.w);
        if (a.paint.w == 4.h) {
            // Project the view ray onto the seat plane in each vehicle's
            // local coordinates, independent of the player's transform.
            float3 look = f.eye - p;
            float ds = dot(look, t.forward);
            float back = a.p.z < 0 ? -.62 : -.15;
            float k = (back - a.p.z) / (abs(ds) < .06 ? copysign(.06f, ds) : ds);
            float y = .257 + 2.46 * t.wheels.w;
            float2 seats = a.p.xy + k * float2(dot(look, t.right), dot(look, t.up)) - float2(0, y);
            a.paint.xyz = half3(half2(clamp(seats, -3.f, 3.f)), half(a.p.y - y));
            a.normal.w = -2.h;
        }
    }
    return {f.camera * float4((t.origin - f.eye) + turn(t, a.p), 1),
            p,
            turn(t, float3(a.normal.xyz)),
            float3(a.paint.xyz),
            float(a.paint.w),
            float(a.normal.w)};
}
float hash(float2 p) {
    float3 q = fract(p.xyx * float3(.1031, .1030, .0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float noise(float2 p) {
    float2 i = floor(p), u = fract(p);
    u = u * u * (3. - 2. * u);
    return mix(mix(hash(i), hash(i + float2(1, 0)), u.x), mix(hash(i + float2(0, 1)), hash(i + 1), u.x), u.y);
}
struct Verge {
    float3 a, b, c, d;
    float4 info;
};
vertex SceneOut blades(uint idx [[vertex_id]], uint patchID [[instance_id]],
                       constant Verge *meadow [[buffer(0)]], constant Frame &f [[buffer(1)]]) {
    Verge a = meadow[patchID];
    uint blade = idx / 3, k = idx % 3;
    float2 seed = float2(blade, a.info.x);
    float u = hash(seed), v = hash(seed + 13.6), h = hash(seed + 25.394);
    float3 root = mix(mix(a.a, a.b, u), mix(a.c, a.d, u), v);
    float dist = length(root - f.eye);
    float end = 24. + f.quality.x * 13.;
    float height = a.info.y * (.36 + .81 * h) * (.72 + .41 * v) * (1. - smoothstep(end * .68, end, dist));
    if (v > a.info.w)
        height = 0.;
    float wind = sin(f.controls.z * 1.86 + root.x * .57 + root.z * .39);
    float2 bend = float2(.051 * wind + hash(seed + 2.51) * .72 - .36, h * .51 - .29);
    float3 tip = root + height * float3(bend.x, 1., bend.y);
    float3 point = k == 2 ? tip : root + normalize(f.right) * ((k == 0 ? -1. : 1.) * (.013 + .022 * h));
    float3 green = mix(float3(.154, .239, .065), float3(.464, .553, .178), hash(seed + 37.12));
    float3 dry = mix(float3(.419, .331, .15), float3(.793, .687, .329), h);
    float3 col = mix(green, dry, a.info.z) * (k == 2 ? 1.32 : .62);
    return {
        f.camera * float4(point - f.eye, 1), point, normalize(float3(.24 * bend.x, 1., .17)), col, 27., 0.};
}
constant float3 haze = float3(.686, .727, .778);
constexpr sampler materialSampler(address::repeat, filter::linear, mip_filter::linear, max_anisotropy(4));
constexpr sampler photoSampler(address::clamp_to_edge, filter::linear, mip_filter::linear);
constexpr sampler skySampler(s_address::mirrored_repeat, t_address::clamp_to_edge, filter::linear,
                             mip_filter::linear);
float3 panorama(float3 d, float3 sun, texture2d<half> skyTex, float blur) {
    float theta = atan2(d.x, d.z);
    float2 st = float2(.455 + theta * .3183099, min(.89f, .898f - asin(clamp(d.y, -1.f, 1.f)) * 1.12f));
    float3 color = float3(skyTex.sample(skySampler, st, level(blur)).rgb);
    color = mix(float3(dot(color, float3(.27, .59, .14))), color, .78);
    color = mix(color, float3(.24, .434, .72), smoothstep(.68, 1., d.y));
    float beam = saturate(dot(sun, d));
    return color +
           float3(1, .95, .87) * (.286 * powr(beam, 6.f) + .49 * powr(beam, 165.f) + .9 * powr(beam, 1800.f));
}
vertex SceneOut skydome(uint id [[vertex_id]], constant Frame &f [[buffer(1)]]) {
    float2 pt = float2(id == 1 ? 3 : -1, id == 2 ? 3 : -1);
    return {float4(pt, 0, 1), f.front + pt.x * f.right + pt.y * f.up, float3(0), float3(0), 0, 0};
}
fragment half4 skyColor(SceneOut q [[stage_in]], constant Frame &f [[buffer(1)]],
                        texture2d<half> skyTex [[texture(1)]], texture2d<half> hills [[texture(12)]]) {
    float3 d = normalize(q.p);
    float3 c = panorama(d, f.sun, skyTex, 0);
    float2 heading = normalize(d.xz);
    float inland = 1. - smoothstep(1320., 2170., f.eye.x + d.x * 1350);
    // Distant ridges, anchored to the world heading. Mirrored indexing
    // makes the rear seam continuous through a complete right-stick orbit.
    if (inland > .001 && d.y < .28) {
        float bearing = atan2(heading.x, heading.y) * .63661977;
        float horizon = .63f - .00038f * f.eye.y;
        float2 st = float2(.35 + bearing, horizon - d.y * 1.56);
        float3 mountain = float3(hills.sample(skySampler, st, level(.39)).rgb);
        float height = 1.f - smoothstep(.17, .28, d.y);
        float3 mist = mix(float3(.67, .733, .79), float3(.808, .815, .824), f.conditions.z);
        mountain = mix(mountain, mist, .12 + .33 * smoothstep(.68, .89, st.y));
        c = mix(c, mountain, inland * height);
    }
    c += float3(.075, .062, .041) * powr(saturate(dot(d, f.sun)), 4.f);
    if (f.quality.z >= 6.) {
        float hazeAmount = f.quality.z == 15. ? .33 : .15;
        c = mix(c, float3(.854, .896, .938), hazeAmount * (1. - smoothstep(.055, .51, d.y)));
    }
    return half4(half3(c), 0);
}
float visibility(float3 p, constant Frame &f, depth2d<float> map, float bias) {
    float3 q = (f.shadow * float4(p, 1)).xyz;
    float2 coord = q.xy * float2(.5, -.5) + .5;
    constexpr sampler comp(coord::normalized, address::clamp_to_edge, filter::linear,
                           compare_func::less_equal);
    float edge = max(abs(q.x), abs(q.y));
    if (edge > 1.)
        return 1.;
    float shadow = map.sample_compare(comp, coord, q.z - bias);
    if (f.quality.x >= 2. && shadow < 1.) {
        float s = (f.quality.x > 2. ? 1.21 : .72) / float(map.get_width());
        shadow = .32 * shadow + .17 * (map.sample_compare(comp, coord + float2(s, 0), q.z - bias) +
                                       map.sample_compare(comp, coord + float2(-s, 0), q.z - bias) +
                                       map.sample_compare(comp, coord + float2(0, s), q.z - bias) +
                                       map.sample_compare(comp, coord + float2(0, -s), q.z - bias));
    }
    return mix(shadow, 1.f, smoothstep(.78, 1., edge));
}
float3 fog(float3 color, float dist) {
    float factor = .32 * smoothstep(20., 440., dist) + .68 * smoothstep(350., 620., dist);
    return mix(color, haze, factor);
}
float inlandDistance(float2 p) {
    float z = p.y;
    return 1910 + 146 * sin(.0031 * z) + 80 * cos(.0052 * z) + 34 * sin(.008 * z) - p.x;
}
float3 water(float2 uv, float3 eye, float dist, float time, float3 sun) {
    float shelf = -inlandDistance(uv) - 56;
    float swell = noise(uv * .093 + time * .13);
    float ripple = noise(uv * float2(1.7, 3.8) + time * .6);
    float bands = shelf * .36 + swell * 1.67 + time * .83;
    float wash = smoothstep(.76, 1., sin(bands) + .21 * ripple) * (1. - smoothstep(0., 57., shelf));
    float3 c =
        mix(float3(.117, .751, .742), float3(.035, .392, .602), smoothstep(-10., 133., shelf + swell * 34));
    c = mix(c, float3(.056, .324, .49), smoothstep(135., 690., shelf));
    float specular = powr(saturate(dot(normalize(sun.xz), -normalize(eye.xz))), 18.f);
    float light =
        smoothstep(.715, .96, ripple) * (.09 + specular * .51) * (1. - smoothstep(130., 670., dist));
    c += light + (swell - .5) * .07 + (ripple - .5) * .065;
    c = mix(c, float3(.93, .996, 1.0),
            saturate(.7 * wash + .82 * (1. - smoothstep(1., 6., shelf + swell * 4))));
    return mix(c, float3(.304, .519, .681), smoothstep(280., 2440., dist));
}
// Differentiate the unwrapped coordinates. Derivatives of fract() produce
// a bright mipmap seam every time the view crosses a tile boundary.
constexpr sampler atlasSampler(address::clamp_to_edge, filter::linear, mip_filter::linear, max_anisotropy(8));
float3 tile4(texture2d<half> tex, float2 local, int piece) {
    float2 offset = float2(piece % 2, piece / 2) * .5;
    float2 dx = dfdx(local) * .485, dy = dfdy(local) * .485;
    float pad = clamp(max(length(dx), length(dy)) * .57, .005, .065);
    float2 st = offset + pad + fract(local) * (.5 - 2 * pad);
    return float3(tex.sample(atlasSampler, st, gradient2d(dx, dy)).rgb);
}
float3 shopfront(texture2d<half> tex, float3 local) {
    float2 uv = float2(.008 + .984 * local.x, (round(local.z) + .027 + .946 * local.y) * .25);
    return float3(tex.sample(atlasSampler, uv).rgb);
}
fragment half4 shade(SceneOut q [[stage_in]], constant Frame &f [[buffer(1)]],
                     depth2d<float> map [[texture(0)]], texture2d<half> skyTex [[texture(1)]],
                     texture2d<half> asphalt [[texture(2)]], texture2d<half> labels [[texture(5)]],
                     texture2d<half> probe [[texture(6)]], texture2d<half> facades [[texture(7)]],
                     texture2d<half> arcade [[texture(8)]], texture2d<half> bitumen [[texture(9)]],
                     texture2d<half> groundTile [[texture(10)]], texture2d<half> signs [[texture(11)]],
                     texture2d<half> paddock [[texture(13)]]) {
    float3 eye = f.eye - q.p;
    float dist = length(eye);
    eye /= max(dist, .001f);
    float3 N = normalize(q.n);
    if (dot(N, eye) < 0)
        N = -N;
    int mat = int(q.m);
    float3 base = q.c;
    float2 uv = q.p.xz;
    if (mat == 19)
        return half4(half3(water(uv, eye, dist, f.controls.z, f.sun)), 0);
    float shadow = visibility(q.p + N * .042f, f, map, .00026);
    float sun = max(dot(N, f.sun), 0.f);
    float facing = saturate(dot(eye, N));
    float3 R = reflect(-eye, N);
    float glare = saturate(dot(R, f.sun));
    float3 direct = float3(.954, .903, .815) * sun * shadow;
    float3 ambient = float3(.398, .435, .495) + .094 * max(N.y, 0.f);
    float3 lit = ambient + direct;
    if (mat == 1 || mat == 25 || mat == 12) {
        float3 scan = float3(asphalt.sample(materialSampler, uv * .208).rgb);
        float aggregate = scan.g - .384;
        float age = noise(uv * .17);
        if (f.quality.x >= 2.) {
            float3 bit = float3(bitumen.sample(materialSampler, uv * .182).rgb);
            aggregate += (bit.g - .31) * .76;
            if (f.quality.x > 2.) {
                float2 delta = float2(.0021, 0);
                float dx = bitumen.sample(materialSampler, uv * .182 + delta).g - bit.g;
                float dz = bitumen.sample(materialSampler, uv * .182 + delta.yx).g - bit.g;
                float3 grainNormal =
                    normalize(N + float3(dx, 0, dz) * .51 * (1. - smoothstep(19., 61., dist)));
                glare = saturate(dot(reflect(-eye, grainNormal), f.sun));
                lit += (dot(grainNormal, f.sun) - dot(N, f.sun)) * shadow * .53;
            }
        }
        if (f.quality.x > 1. && dist < 75.) {
            float macro = asphalt.sample(materialSampler, uv * float2(.061, .057) + .31).g;
            aggregate += (macro - .384) * .31;
            float grain = noise(uv * 22.);
            aggregate += .056 * (grain - .5) * (1 - smoothstep(8., 38., dist));
        }
        if (mat == 25) {
            // Rubber collects under both tyres and on the outer edges of the racing line.
            float x = abs(q.c.x);
            float wear = 1. - smoothstep(.48, 2.75, x + .37 * age);
            float tyre = 1. - smoothstep(.06, .68, abs(x - .84 + .135 * (age - .5)));
            float chips = step(.876, noise(uv * 12.f)) * smoothstep(2.2, 4.2, x);
            base = float3(.383, .371, .36) + .49 * aggregate + .062 * (age - .5);
            base *= 1. - .148 * wear - .078 * tyre - .32 * chips;
            base += .019 * (noise(uv * 4.2) - .5);
        } else if (mat == 1) {
            float lane = abs(q.c.x);
            float center = (q.c.z > 11)  ? q.c.z * (lane > q.c.z * .468 ? .712 : .287)
                           : q.c.z > 9.5 ? q.c.z * (lane > q.c.z * .462 ? .696 : .237)
                                         : (q.c.z - .55) * .5;
            float dust = smoothstep(q.c.z - 1.55, q.c.z, lane);
            float paths = 1 - smoothstep(.13, .65, abs(abs(lane - center) - .825) + .08 * noise(uv));
            float seams = 1. - smoothstep(.001, .01, abs(fract((q.c.x + .65) * .278) - .5));
            base = float3(.363, .359, .357) + aggregate * .43 + (age - .5) * .046 +
                   (noise(uv * 1.67) - .5) * .016;
            base -= .034 * paths + .024 * seams;
            if (f.quality.x >= 2.) {
                float curb = smoothstep(q.c.z - 1.32, q.c.z, lane);
                base *= 1. - .27 * curb;
                float2 local = float2(q.c.x * .26, q.c.y * .128);
                float2 panel = abs(fract(local) - .5);
                float pass = hash(floor(local));
                float patch =
                    smoothstep(.53, .68, pass) * (1. - smoothstep(.39, .492, max(panel.x, panel.y)));
                base += (pass - .83) * patch * .112;
                base *= .965 + .077 * noise(uv * .063);
                if (q.c.z > 9.8 && q.c.z < 10.3 && dist < 70.) {
                    // Recessed cast-iron inspection lids and kerb drains.
                    float2 p = float2(lane - 3.85,
                                      fract((q.c.y + (q.c.x < 0 ? 6.6 : 0)) * .0234375) * 42.66 - 21.33);
                    float r = length(p);
                    if (r < .426) {
                        float tread =
                            step(.57, fract((p.x + p.y) * 23.)) * step(.58, fract((p.x - p.y) * 23.));
                        float rings = .112 * smoothstep(.33, .34, r) - .146 * smoothstep(.38, .395, r);
                        base = mix(base, float3(.205, .198, .186) + tread * .14 + rings,
                                   1. - smoothstep(.395, .422, r));
                    }
                    if (lane > q.c.z - .59 && abs(p.y) < .632) {
                        base = float3(.228, .216, .208) - step(.43, fract(12. * p.y)) * .129;
                    }
                }
            }
            base += dust * float3(.06, .033, .014);
        } else {
            base *= .96 - smoothstep(.054, .23, abs(aggregate)) * .48;
            base *= .78 + .21 * age;
            if (f.quality.x >= 2.)
                base *= .93 - .16 * smoothstep(.071, .24, abs(aggregate));
        }
    } else if (mat == 2) {
        float3 terrain = float3(asphalt.sample(materialSampler, uv * .168).rgb);
        float field = noise(uv * .029);
        base = mix(float3(.258, .298, .129), float3(.657, .559, .311), field * field);
        float outback = smoothstep(1570., 2220., -uv.x) * smoothstep(-2160., -1480., uv.y);
        float downs = smoothstep(1660., 2300., -uv.y);
        base = mix(base, mix(float3(.624, .505, .263), float3(.48, .447, .177), field), downs);
        base = mix(base, mix(float3(.526, .238, .123), float3(.705, .455, .274), field), outback);
        if (uv.x < -4400.) {
            float mow = .5 + .5 * cos((uv.y + .34 * uv.x) * 1.8);
            base = mix(float3(.129, .224, .084), float3(.427, .506, .219), field * .82 + .095 * mow);
        }
        if (f.quality.x >= 1. && dist < 150 && (uv.x < -4400. || (outback < .38 && inlandDistance(uv) > 0))) {
            float tufts = noise(uv * 2.23);
            float strands = noise(uv * float2(11.81, 4.17) + tufts * 2.7);
            float blades = noise(uv * float2(6.71, 22.1) - tufts * 1.77);
            float grain = (.7 * strands + .49 * blades - .6) + .29 * (tufts - .5);
            base = base * (1. + .61 * grain) + float3(.086, .126, .042) * smoothstep(.57, .81, tufts);
        }
        if (uv.x > 1400.) {
            float beach = -inlandDistance(uv);
            base = mix(base, float3(.735, .484, .308) * (.83 + .212 * sin(q.p.y * 1.46 + field * 7.)),
                       smoothstep(12., 19., beach));
            base = mix(base, float3(.971, .803, .597), smoothstep(35., 42., beach));
            base *= 1. - smoothstep(47., 56., beach) * .27;
        }
        base *= .63 + terrain.g * .63 + .21 * noise(uv * .68) + .28 * (noise(uv * .153) - .5);
        if (f.quality.x >= 2. && dist < 182) {
            float3 grass = tile4(groundTile, uv * .232, 0);
            float3 straw = tile4(groundTile, uv * .193 + float2(.43, .37), 1);
            float dry = saturate(.13 + .8 * smoothstep(.29, .78, field) + downs * .27 + outback * .57);
            float3 turf = mix(grass * float3(.92, .92, .79), straw, dry);
            float cover = uv.x > 1400 ? smoothstep(-25., -10., inlandDistance(uv)) : 1.;
            float a = (1. - smoothstep(55., 182., dist)) * cover;
            base = mix(base, turf, a * (.41 - .25 * outback));
            base *= 1. + a * .49 * (turf.g - .375);
        }
    } else if (mat == 26) {
        float ripple = sin(q.p.y * 31.4);
        base *= .865 + .29 * ripple + .16 * powr(saturate(ripple), 7.f);
    } else if (mat == 20) {
        float2 stone = uv + float2(1.34, -.11) * q.p.y;
        if (f.quality.x >= 2.) {
            float2 rockPoint = float2(abs(N.x) > abs(N.z) ? uv.y : uv.x, -q.p.y);
            float3 rock = tile4(groundTile, rockPoint * .135, 3);
            base = mix(base, rock * (float3(.36, .31, .28) + base * .83), .77);
        }
        float strata = q.p.y * .74 + noise(uv * .041) * 1.32 + .11 * noise(stone * .6);
        base *= .76 + .34 * noise(stone * .41) + .14 * noise(stone * 3.3) -
                .25 * powr(abs(sin(strata * 3.14)), 12.f);
        base *= .69 + .31 * smoothstep(.4, 2.6, q.p.y);
    } else if (mat == 21) {
        int key = int(round(q.c.z)), kind = key % 4;
        float3 pane = tile4(facades, q.c.xy, kind);
        float tone = float(key / 4) * .25;
        base = pane * mix(float3(.819, .914, .99), float3(1.12, 1.015, .88), tone);
        // Reflections are stronger on the glass tower and only weakly
        // visible on brick and sandstone. Deep shadows retain skylight.
        float amount = kind == 0 ? .43 : kind == 3 ? .24 : .11;
        float3 sky = panorama(R, f.sun, skyTex, 3);
        float3 reflectance = mix(float3(.18, .205, .235), sky, smoothstep(.015, .46, R.y));
        base *= .88 + .13 * noise(uv * .054 + q.p.y * .052);
        lit = float3(.64, .681, .75) + direct * .55;
        base += reflectance * amount * (.26 + .46 * powr(1.f - facing, 3.f));
        base += shadow * amount * powr(glare, 92.f) * 1.1;
    } else if (mat == 33) {
        base = shopfront(arcade, q.c);
        lit = float3(.78, .78, .77) + direct * .31;
        float3 street = mix(float3(.18, .19, .2), float3(.43, .52, .57), smoothstep(-.081, .21, R.y));
        base = mix(base, street, .043 + .23 * powr(1. - facing, 4.f));
        base *= .84 + .16 * smoothstep(.0, .13, 1. - q.c.y);
    } else if (mat == 34) {
        float2 p = uv * float2(1.325, 1.325);
        float2 cell = abs(fract(p) - .5);
        float slab = hash(floor(p));
        float width = clamp(fwidth(p.x) + fwidth(p.y), .003, .11);
        float line = 1. - smoothstep(.431 - width, .496, max(cell.x, cell.y));
        float grain = asphalt.sample(materialSampler, uv * .325).r;
        base = float3(.56, .541, .514) * (.69 + .38 * grain + .17 * slab - .14 * (1 - line));
    } else if (mat == 22) {
        float grit = float(asphalt.sample(materialSampler, uv * .225).r) - .4;
        float wheels = abs(abs(abs(q.c.x) - 2.91) - .825);
        float track = 1. - smoothstep(.03, .63, wheels + .21 * noise(uv * 2.1));
        base = mix(float3(.557, .263, .141), float3(.744, .416, .242), noise(uv * .264));
        base += .69 * grit - .079 * track + .098 * (noise(uv * .98) - .5);
        base += .086 * (noise(uv * 7.4) - .5);
        base += .049 * (noise(uv * float2(1., 7.3)) - .5);
        if (f.quality.x >= 2.)
            base = mix(base, tile4(groundTile, uv * .207, 2), .49);
        base -= .126 * smoothstep(q.c.z - 1.3, q.c.z, abs(q.c.x));
    } else if (mat == 10) {
        float2 concrete = uv + float2(q.p.y * .35, -q.p.y);
        base *= .761 + .22 * noise(concrete * 1.3) +
                .36 * float(asphalt.sample(materialSampler, concrete * .28).r);
    } else if (mat == 11) {
        float2 st = float2(q.c.x + q.c.y, q.c.x - q.c.y) * .92;
        float2 block = abs(fract(st) - .5);
        float seam = max(block.x, block.y);
        float raw = noise(q.c.xy * 4.2);
        float levels = .072 * hash(floor(st)) - .124 * smoothstep(.421, .5, seam) + .083 * raw;
        float pits = 1. - smoothstep(.10, .15, length(block));
        base = float3(.46, .441, .406) + levels - .23 * pits;
        base *= .71 + .245 * smoothstep(.05, 2.f, q.c.y);
    }
    float3 result = base * lit;
    if (mat == 1 || mat == 25 || mat == 12 || mat == 2 || mat == 0 || mat == 22) {
        float2 delta = uv - f.player.xz;
        float2 local = float2(dot(delta, f.axis.zx * float2(1, -1)), dot(delta, f.axis.xz));
        float ao = 1 - smoothstep(.62, 1.51, length(local * float2(1., .466)));
        result *= 1 - .4 * (1 - smoothstep(.1, .54, abs(abs(local.x) - .88))) *
                          (1 - smoothstep(.1, .6, abs(abs(local.y) - 1.26)));
        result *= 1. - .59 * ao;
        if (mat == 1 || mat == 25 || mat == 12) {
            float silver = powr(1.f - facing, 4.f);
            if (f.quality.x > 2. && mat != 12) {
                float roughness = noise(uv * .18) * .53 + .43;
                float3 env = float3(.63, .698, .747);
                if (dist < 53. && R.y > .01) {
                    float2 st = .5 + float2(.5, -.5) * R.xz / (1 + R.y);
                    half4 pixel = probe.sample(photoSampler, st, level(0));
                    env =
                        mix(env, float3(pixel.rgb), float(pixel.a) * .63 * (1. - smoothstep(22., 53., dist)));
                }
                result += env * roughness * silver * (.067 + .052 * shadow) * (1. - ao);
            }
            result +=
                shadow * (1 - ao) *
                (.074 * silver + (.65 * powr(glare, 19.f) + .19 * powr(glare, 6.f)) * float3(1, .93, .82)) *
                (.6 + .4 * noise(uv * 2));
        }
    }
    if (mat == 3 || mat == 4 || mat == 5 || mat == 13) {
        float fres = powr(1.f - facing, 3.7f);
        float3 env = panorama(R, f.sun, skyTex, mat == 5 ? 3.6 : 1.1);
        float3 reflected = mix(float3(.168, .165, .162), env, smoothstep(-.12f, .04f, R.y));
        if ((q.body > .5 || (f.quality.x > 1. && dist < 48.)) && R.y > -.045) {
            float2 st = .5 + float2(.5, -.5) * R.xz / max(.01, 1. + R.y);
            half4 tree = probe.sample(photoSampler, st, level(0));
            reflected = mix(reflected, float3(tree.rgb), float(tree.a) * smoothstep(-.045, .03, R.y));
        }
        if (q.body > .5) {
            float ridge =
                smoothstep(-.018, .01, R.y) * (1. - smoothstep(.067, .13, R.y + .052 * noise(R.xz * 15)));
            reflected = mix(reflected, float3(.135, .151, .162), ridge * .74);
        }
        reflected *= .83 + .17 * shadow;
        if (f.conditions.x > .001 && q.body > .5) {
            float along = dot(R, f.axis);
            float banks = abs(dot(R.xz, f.axis.zx * float2(1, -1)));
            float lamp = smoothstep(.75, .976, cos(f.conditions.y * .523599 + along * 9.)) *
                         (1. - smoothstep(.04, .19, abs(banks - .66))) * smoothstep(.01, .38, R.y);
            reflected =
                mix(reflected, float3(.104, .118, .139) + float3(.82, .76, .69) * lamp, f.conditions.x * .83);
        }
        if (q.body > .5 && mat == 3 && f.quality.x > 1.) {
            float fleck = hash(floor(float2(dot(q.p - f.player, f.axis), q.p.y) * 670));
            reflected += .037 * (fleck - .5) * sun;
        }
        float sparkle = shadow * (2.5 * powr(glare, 230.f) + .48 * powr(glare, 37.f));
        if (mat == 3) {
            result = base * (ambient * .83 + direct * .79) * (.65 + .43 * max(N.y + .39, 0.f));
            result += base * (.17 * smoothstep(.02, .19, R.y) + .1 * powr(glare, 3.f));
            float coat = f.quality.x > 1. ? .239 : .191;
            result = mix(result, reflected, coat + .61 * fres) + sparkle * .85;
            result += .091 * shadow * powr(glare, 11.f) * float3(1., .93, .84);
        } else if (mat == 4) {
            float3 through = base * .235;
            if (q.body > .5) {
                // A dark cockpit seen through tinted, curved glass. Project
                // the line of sight onto the plane of each front headrest.
                float3 rel = q.p - f.player;
                float3 side = float3(f.axis.z, 0, -f.axis.x);
                float front = dot(rel, f.axis);
                float ray = abs(dot(eye, f.axis)) > .01 ? dot(eye, f.axis) : .01;
                float t = (front + .36) / ray;
                float2 seat = float2(abs(dot(rel - eye * t, side)) - .366, rel.y - eye.y * t - 1.055);
                float occlusion = (1 - smoothstep(.8, 1., length(seat * float2(6.5, 5.4)))) * step(0., t);
                through += float3(.056, .074, .079) * smoothstep(.81, 1.29, rel.y);
                through *= 1. - .83 * occlusion;
            }
            if (q.body < -1.5) {
                float2 coord = float2(abs(q.c.x) - .378, q.c.y);
                float head = 1. - smoothstep(.73, 1., length(coord * float2(6.8, 6.9)));
                float seat = 1. - smoothstep(.74, 1., length((coord + float2(0, .32)) * float2(3.74, 3.88)));
                float mirror = 1. - smoothstep(.064, .073, abs(q.c.y - .197) + .29 * abs(q.c.x));
                float rear = 1. - smoothstep(.624, .858, abs(q.c.x));
                float light = smoothstep(-.14, .06, q.c.z) * rear;
                through = mix(float3(.038, .051, .059), float3(.28, .32, .348), light);
                through *= 1. - .84 * max(head, max(mirror, seat));
            }
            result = mix(through, reflected, .39 + .53 * fres) + sparkle;
        } else if (mat == 5)
            result = mix(result, reflected, .39 + .28 * fres) + sparkle * .55;
        else
            result = base * lit + .04 * reflected + .25 * sparkle;
    }
    if (mat == 29) {
        float seam = abs(fract(q.p.y * .682) - .5);
        float raw = noise(q.p.xz * 1.36 + q.p.y);
        result = base * lit * (.83 + .25 * raw - .14 * smoothstep(.468, .499, seam));
    }
    if (f.conditions.x > .001 && mat != 6 && mat != 16) {
        float local = dot(q.p - f.player, f.axis);
        float pool = .5 + .5 * cos((f.conditions.y + local) * .523599);
        float inside = f.conditions.x * (1 - smoothstep(24., 69., dist));
        float beam = smoothstep(.2, 3., local) * (1. - smoothstep(7., 32., local)) *
                     (1. - smoothstep(2., 6.5, abs(dot((q.p - f.player).xz, f.axis.zx * float2(1, -1)))));
        result *= mix(float3(1), float3(.68, .69, .76) + pool * pool * float3(.46, .4, .29), inside);
        if (mat == 1 || mat == 12)
            result += inside * (.104 * beam + .041 * pool * pool) * float3(1, .91, .74);
    }
    if (mat == 16) {
        float brake = smoothstep(.01, .22, q.body > .5 ? f.controls.x : -q.body);
        result = base * (.715 + brake * .87) + float3(.19, .05, .018) * brake + .046 * powr(glare, 4.f);
    }
    if (mat == 17) {
        float2 st = float2(590 + q.c.x * 1270, 2048 - 440 + (.704 - q.c.y) * 2100);
        float a = labels.sample(photoSampler, st / 2048).r;
        result = mix(float3(.072, .082, .11), float3(.825, .867, .9), a);
    }
    if (mat == 18) {
        float2 st = float2(320 - 235, 2048 - 274) + q.c.xy * float2(470, 182);
        float a = labels.sample(photoSampler, st / 2048).r;
        result = mix(float3(.814, .83, .812), float3(.04, .086, .075), a) * (.753 + direct * .425);
    }
    if (mat == 6)
        result = base * 1.12;
    if (mat == 7)
        result = base * (ambient + .55 * direct) * (.56 + .44 * max(0.f, N.y));
    if (mat == 9)
        result = base * (.85 + .24 * sun + .15 * max(0.f, N.y));
    if (mat == 14)
        result = base * (.52 + direct * .66) + .056 * powr(glare, 11.f);
    if (mat == 15) {
        float2 grid = (q.p.xy + float2(q.p.z * .57, 0)) * 75;
        grid.x += .5 * step(.5, fract(grid.y * .5));
        result = base * lit * (.46 + .68 * smoothstep(.301, .432, length(fract(grid) - .5)));
    }
    if (mat == 28) {
        int key = int(round(q.c.z));
        float row = 29. + 56. * float(key % 6) + 478. * float(key / 6);
        float2 uvLabel = float2(990. + (q.c.x - .5) * 550., 2048. - row + (q.c.y - .74) * 53.);
        float alpha = labels.sample(photoSampler, uvLabel / 2048.).r;
        result = mix(float3(.084, .112, .136) * lit, float3(.97, .991, .931) * (.8 + .2 * shadow), alpha);
    }
    if (mat == 36) {
        float3 interior = float3(paddock.sample(atlasSampler, q.c.xy).rgb);
        result = interior * (q.c.z > 0 ? (.76 + direct * .22) : (.61 + direct * .35));
    }
    if (mat == 35) {
        int key = int(round(q.c.z)) % 16, square = key - 6;
        float2 st = key < 6 ? float2((key % 2) * 1024 + 4, (key / 2) * 320 + 4) + q.c.xy * float2(1016, 312)
                            : float2(square % 4, square / 4) * 512. + float2(3, 963) + q.c.xy * 506.;
        // Junction boards identify the crossing road, with lateral arrows.
        if (q.c.z > 15 && q.c.y > .57 && abs(q.c.x - .5) > .32) {
            bool right = q.c.x > .5;
            float2 p = (st - float2((key % 2) * 1024 + (right ? 924 : 100), (key / 2) * 320 + 235));
            st += float2(-p.y, p.x) * (right ? 1.f : -1.f) - p;
        }
        float3 pigment = float3(signs.sample(atlasSampler, st / 2048.).rgb);
        float sheen = powr(saturate(facing), 10.f) * .18;
        result = pigment * (float3(.72, .746, .76) + direct * .41 + sheen);
    }
    if (mat == 24) {
        // Keep the opaque world pass eligible for early depth testing.
        int key = int(round(q.c.z));
        float2 st =
            float2(1610. + (q.c.x - .5) * 368., 2048. - 32. - float(key % 12) * 54. + (q.c.y - .78) * 52.);
        float alpha = labels.sample(photoSampler, st / 2048.).r;
        const float3 panels[] = {float3(6, 84, 63),    float3(32, 89, 88), float3(168, 73, 43),
                                 float3(181, 138, 65), float3(39, 57, 73), float3(135, 63, 52)};
        result = mix(panels[clamp(key / 12, 0, 5)] * lit / 255.,
                     float3(.96, .991, .91) * (.858 + .142 * shadow), alpha);
    }
    if (mat == 30) {
        float2 st = float2(1920. + (q.c.x - .5) * 159., 2048. - (25. + 36. * q.c.z + q.c.y * 30. - 5.));
        float letter = labels.sample(photoSampler, st / 2048.).r;
        result = mix(float3(.064, .071, .076), float3(.896, .912, .939), letter) * (.83 + .23 * sun);
    }
    if (mat == 31) {
        float a = atan2(q.c.x, q.c.y), rad = length(q.c.xy);
        float2 holes = float2(fract(a * 4.77465 + floor(rad * 7.) * .32), fract(rad * 7.)) - .5;
        float vent = 1. - smoothstep(.14, .26, length(holes));
        result = (float3(.391, .387, .385) + .048 * cos(rad * 160.)) * (1. - vent * .91) * (.66 + .36 * sun);
    }
    if (mat == 23) {
        float3 local = q.p - f.eye;
        float2 weave =
            float2(dot(local, f.axis.zxy * float3(1., 0., -1.)), local.y + .5 * dot(local, f.axis)) * 846;
        float grain = noise(weave);
        result = base * (.67 + .25 * max(N.y, 0.f) + .24 * grain) + .094 * powr(1.f - facing, 2.3f) +
                 .07 * powr(glare, 4.f);
    }
    return half4(half3(fog(result, dist * 620.f / f.quality.y)), half(q.body > .5 ? 0 : saturate(12 / dist)));
}

struct Plant {
    float4 base, shape;
};
struct Leaf {
    float4 position [[position]];
    float3 p;
    float2 st;
    float light;
    float kind [[flat]];
};
constant float2 corners[6] = {float2(0, 0), float2(1, 0), float2(0, 1),
                              float2(0, 1), float2(1, 0), float2(1, 1)};
Leaf prepareLeaf(Plant a, uint id, constant Frame &f, bool cast) {
    int kind = int(a.base.w);
    bool tree = kind < 4, extra = id >= 6;
    float3 offset = a.base.xyz - f.eye;
    float dist = length(offset);
    float detail = f.quality.x;
    float limit = cast ? 173 : (tree ? f.quality.y : (kind == 6 ? 123 + detail * 33 : 59 + detail * 24));
    if (!tree && kind != 6 && fract(a.shape.w * 7.3) > min(1., .44 + detail * .204))
        return {float4(-2, -2, 0, 1), float3(0), float2(0), 0, 0};
    if (dist > limit ||
        (!cast && dot(f.front, offset) <
                      dist * rsqrt(1.f + dot(f.right, f.right) + dot(f.up, f.up)) - a.shape.y * 1.5) ||
        (extra && dist > (tree ? 82 : 32)))
        return {float4(-2, -2, 0, 1), float3(0), float2(0), 0, 0};
    float2 st = corners[id % 6];
    float2 right = normalize((cast ? f.sun.xz : offset.xz).yx * float2(1, -1));
    if (!tree)
        right = float2(sin(a.shape.w), cos(a.shape.w));
    if (extra)
        right = right.yx * float2(1, -1);
    float width = a.shape.x;
    float height = a.shape.y;
    float3 p =
        a.base.xyz + float3(right.x * width * (st.x - .5), height * st.y, right.y * width * (st.x - .5));
    if (!tree) {
        float sway = sin(a.base.x * .57 + a.base.z * .39 + f.controls.z * 1.85) +
                     .4 * sin(a.base.z * 2.65 + f.controls.z * 2.4);
        p.xz += float2(.078, .041) * sway * st.y * min(height, 1.32f);
    }
    if (!tree)
        p.y -= height * .6 * smoothstep(limit * .63, limit, dist);
    if (extra) {
        float fade = 1. - smoothstep(tree ? 54.f : 15.f, tree ? 82.f : 32.f, dist);
        p.xz = a.base.xz + (p.xz - a.base.xz) * fade;
    }
    if (a.shape.w > 3.14159)
        st.x = 1 - st.x;
    st.y = 1 - st.y;
    if (tree)
        st = (.011 + .978 * st + float2(kind % 2, kind / 2)) * .5;
    else {
        const float top[4] = {.009, .286, .503, .721};
        const float end[4] = {.244, .471, .703, .97};
        st = float2(.007 + .986 * st.x, mix(top[kind - 4], end[kind - 4], st.y));
    }
    return {cast ? f.shadow * float4(p, 1) : f.camera * float4(p - f.eye, 1), p, st, a.shape.z, a.base.w};
}
vertex Leaf plantVertex(uint id [[vertex_id]], uint inst [[instance_id]],
                        const device Plant *plants [[buffer(0)]], constant Frame &f [[buffer(1)]]) {
    return prepareLeaf(plants[inst], id, f, false);
}
vertex Leaf plantCast(uint id [[vertex_id]], uint inst [[instance_id]],
                      const device Plant *plants [[buffer(0)]], constant Frame &f [[buffer(1)]]) {
    return prepareLeaf(plants[inst], id, f, true);
}
fragment void leafDepth(Leaf q [[stage_in]], texture2d<half> trees [[texture(3)]],
                        texture2d<half> grass [[texture(4)]]) {
    half alpha = q.kind < 4 ? trees.sample(photoSampler, q.st).a : grass.sample(photoSampler, q.st).a;
    if (alpha < .52h)
        discard_fragment();
}
fragment half4 leafColor(Leaf q [[stage_in]], constant Frame &f [[buffer(1)]],
                         depth2d<float> map [[texture(0)]], texture2d<half> trees [[texture(3)]],
                         texture2d<half> grass [[texture(4)]]) {
    half4 tex = q.kind < 4 ? trees.sample(photoSampler, q.st) : grass.sample(photoSampler, q.st);
    if (tex.a < .228h)
        discard_fragment();
    float dist = distance(q.p, f.eye);
    float shade = q.kind < 4 ? .76 : visibility(q.p, f, map, .0024);
    float3 col = float3(tex.rgb);
    col = mix(float3(dot(col, float3(.27, .59, .14))), col, q.kind == 3 ? .85 : .73);
    if (q.kind >= 4) {
        float colorShift = noise(q.p.xz * .221);
        col *= mix(float3(.79, .94, .73), float3(1.09, 1.08, .94), colorShift);
        if (q.p.x < -4400)
            col *= float3(.73, .89, .71);
    } else if (q.p.x < -4400) {
        col *= float3(.763, .889, .777);
        col *= .73 + .38 * noise(q.p.xz * .067 + q.p.y * .089);
    }
    col *= q.light * mix(float3(.52, .573, .677), float3(1.07, 1., .89), shade);
    if (q.kind < 4)
        col *= float3(.905, .971, 1.042);
    if (q.kind < 4 && f.quality.x >= 2. && dist < 123) {
        float sun = visibility(q.p, f, map, .004);
        col *= .75 + .25 * sun;
    }
    return half4(half3(fog(col, dist * 620.f / f.quality.y)), saturate((tex.a - .2h) * 1.68h));
}

vertex Leaf probeVertex(uint id [[vertex_id]], uint inst [[instance_id]],
                        const device Plant *plants [[buffer(0)]], constant Frame &f [[buffer(1)]]) {
    Plant a = plants[inst];
    float3 delta = a.base.xyz - f.player - float3(0, .99, 0);
    if (a.base.w >= 4 || length(delta) > 105)
        return {float4(-2, -2, 0, 1), float3(0), float2(0), 0, 0};
    float2 st = corners[id];
    float2 right = normalize(delta.zx * float2(1, -1));
    float3 rel = delta + float3(right.x * a.shape.x * (st.x - .5), a.shape.y * st.y,
                                right.y * a.shape.x * (st.x - .5));
    float r = length(rel);
    float w = max(.01, r + rel.y);
    if (a.shape.w > 3.14159)
        st.x = 1 - st.x;
    st.y = 1 - st.y;
    int kind = int(a.base.w);
    st = (.011 + .978 * st + float2(kind % 2, kind / 2)) * .5;
    return {float4(rel.xz, r / 145 * w, w), rel, st, a.shape.z, a.base.w};
}
fragment half4 probeColor(Leaf q [[stage_in]], texture2d<half> trees [[texture(3)]]) {
    half4 c = trees.sample(photoSampler, q.st);
    if (c.a < .47h)
        discard_fragment();
    return half4(c.rgb * half3(.68h, .741h, .75h) * half(q.light), 1);
}
struct Post {
    float4 p [[position]];
    float2 uv;
};
vertex Post blitVertex(uint idx [[vertex_id]]) {
    float2 pt = float2(idx == 1 ? 3 : -1, idx == 2 ? 3 : -1);
    return {float4(pt, 0, 1), pt * float2(.5, -.5) + .5};
}
fragment half4 lightGather(Post q [[stage_in]], constant Frame &f [[buffer(1)]],
                           texture2d<half> image [[texture(0)]], depth2d<float> surface [[texture(1)]]) {
    float2 px = 1.f / float2(image.get_width(), image.get_height());
    half occlusion = 1.h;
    // Detect concavities in opposing depth samples. A road plane's two
    // slopes cancel. Reject silhouettes beyond a local world-space radius.
    constexpr sampler raw(coord::normalized, address::clamp_to_edge, filter::nearest);
    float z = surface.sample(raw, q.uv);
    float eyeDepth = .069f / max(z, 1.e-6f);
    if (eyeDepth < 67.f) {
        float radius = clamp(.29f + eyeDepth * .054f, .31f, 1.47f);
        float spread = min(48.f, image.get_height() * .29f * radius / (eyeDepth * length(f.up)));
        float ao = 0;
        const float2 pattern[] = {float2(.241, .093), float2(-.167, .42), float2(.563, -.48),
                                  float2(.52, .84)};
        for (int i = 0; i < 4; i++) {
            float2 shift = pattern[i] * px * spread;
            float2 pair = float2(surface.sample(raw, q.uv + shift), surface.sample(raw, q.uv - shift));
            float2 diff = (eyeDepth - .069f / max(pair, float2(1.e-6f))) / radius;
            float2 slopes = diff * (1.f - smoothstep(.47f, 1.0f, abs(diff)));
            ao += saturate((slopes.x + slopes.y - .028f) * 2.92f);
        }
        occlusion = half(1.f - .068f * ao * (1.f - smoothstep(28.f, 67.f, eyeDepth)));
    }
    // Compact bright-source bloom on sun glints, lamps and brake lights.
    half3 halo = half3(0);
    for (int j = 0; j < 6; j++) {
        float a = 2.39996 * float(j);
        float2 delta = float2(cos(a), sin(a)) * px * (2. + float(j) * 1.32);
        half3 h = image.sample(photoSampler, q.uv + delta).rgb;
        halo += max(half3(0), h - .77h);
    }
    return half4(halo * .36h, occlusion);
}
fragment half4 develop(Post q [[stage_in]], constant Frame &f [[buffer(1)]],
                       texture2d<half> image [[texture(0)]], texture2d<half> lighting [[texture(1)]]) {
    float2 d = q.uv - float2(.5, .413);
    half4 center = image.sample(photoSampler, q.uv);
    half3 c = center.rgb;
    float amount = f.drive.x * float(center.a) * smoothstep(.11, .5, length(d));
    if (amount > .012) {
        float2 step = d * .025 * amount;
        for (int i = 1; i <= 3; i++) {
            c += image.sample(photoSampler, q.uv - step * float(i) / 3).rgb;
            c += image.sample(photoSampler, q.uv + step * float(i) / 3).rgb;
        }
        c *= 1.h / 7.h;
    }
    if (f.quality.x > 2.) {
        float2 px = 1. / float2(image.get_width(), image.get_height());
        half3 around = (image.sample(photoSampler, q.uv + float2(px.x, 0)).rgb +
                        image.sample(photoSampler, q.uv - float2(px.x, 0)).rgb +
                        image.sample(photoSampler, q.uv + float2(0, px.y)).rgb +
                        image.sample(photoSampler, q.uv - float2(0, px.y)).rgb) *
                       .25h;
        half4 indirect = lighting.sample(photoSampler, q.uv);
        c *= indirect.a;
        c += clamp(c - around, -.049h, .049h) * .28h;
        c += max(half3(0), around - .86h) * .09h;
        c += indirect.rgb * .195h;
        half luminance = dot(c, half3(.256h, .657h, .087h));
        c = mix(half3(luminance), c, .936h);
        half3 highs = max(c - .704h, half3(0));
        c -= highs * highs * .51h;
        c += half3(.012h, .014h, .018h) * (1.h - luminance);
    }
    // Lens falloff and a gentle photographic shoulder.
    half3 graded = (c - .41h) * 1.065h + .413h;
    graded = max(graded, half3(.015h));
    graded *= half3(1.018h, 1.0h, .992h);
    graded *= 1.03h - .31h * half(dot(d, d));
    return half4(graded, 1);
}
struct UIVertex {
    float2 p, uv;
    float4 c;
};
struct UiOut {
    float4 pos [[position]];
    float2 uv;
    half4 c;
};
vertex UiOut overlay(uint idx [[vertex_id]], const device UIVertex *ui [[buffer(0)]],
                     constant float2 &size [[buffer(1)]]) {
    UIVertex a = ui[idx];
    return {float4(a.p / size * float2(2, -2) + float2(-1, 1), 0, 1), a.uv, half4(a.c)};
}
fragment half4 ink(UiOut q [[stage_in]], texture2d<half> atlas [[texture(0)]]) {
    constexpr sampler s(filter::linear, mip_filter::linear);
    return half4(q.c.rgb, q.c.a * atlas.sample(s, q.uv).r);
}

struct Mist {
    float4 origin, motion;
};
struct SmokeOut {
    float4 position [[position]];
    float2 uv;
    float3 info;
};
vertex SmokeOut spray(uint id [[vertex_id]], uint inst [[instance_id]], constant Mist *cloud [[buffer(0)]],
                      constant Frame &f [[buffer(1)]]) {
    Mist a = cloud[inst];
    float age = a.origin.w, life = age / 1.55;
    float2 uv = corners[id] * 2 - 1;
    float3 p = a.origin.xyz + float3(a.motion.x * age, .73 * age + .14 * life * life, a.motion.y * age);
    float radius = .29 + 1.68 * age + .12 * a.motion.w;
    p += (normalize(f.right) * uv.x + normalize(f.up) * uv.y) * radius;
    return {f.camera * float4(p - f.eye, 1), uv, float3(life, a.motion.z, a.motion.w)};
}
fragment half4 vapor(SmokeOut q [[stage_in]], constant Frame &f [[buffer(1)]]) {
    float life = q.info.x;
    float2 uv = q.uv * 1.57 + q.info.z * 5 + life * float2(.9, -.93);
    float density = noise(uv) * .57 + noise(uv * 3.24) * .3 + noise(uv * 7.29) * .13;
    float alpha =
        (1 - smoothstep(.01, .94, dot(q.uv, q.uv))) * density * (1 - life) * smoothstep(0., .06, life);
    float3 color = q.info.y < 0 ? float3(.695, .532, .335) : float3(.824, .831, .84);
    return half4(half3(color * (.84 + .23 * density) * (1 - .41 * f.conditions.x)),
                 half(alpha * abs(q.info.y) * .69));
}
// Project the skyline into the same upward-facing probe as the trees.
struct BuildingOut {
    float4 position [[position]];
    float3 color;
    float height;
    float material [[flat]];
    float shade;
};
vertex BuildingOut reflectLand(uint id [[vertex_id]], const device Vertex *v [[buffer(0)]],
                               constant Frame &f [[buffer(1)]]) {
    Vertex a = v[id];
    float3 rel = a.p - f.player - float3(0, .98, 0);
    float r = length(rel), w = max(.05, r + max(rel.y, 0.f));
    float3 base = float3(a.paint.xyz);
    if (a.paint.w == 6.h)
        base *= 1.48;
    else if (a.paint.w == 28.h || a.paint.w == 24.h || a.paint.w == 35.h || a.paint.w == 36.h)
        base = float3(.15, .19, .22);
    else if (a.paint.w == 1.h || a.paint.w == 25.h || a.paint.w == 22.h)
        base = float3(.32);
    float shade = .59 + .43 * abs(dot(float3(a.normal.xyz), f.sun));
    return {float4(rel.xz, r / 145 * w, w), base, rel.y, float(a.paint.w), shade};
}
fragment half4 reflectColor(BuildingOut q [[stage_in]], texture2d<half> facades [[texture(7)]],
                            texture2d<half> arcade [[texture(8)]]) {
    if (q.height < .04f)
        discard_fragment();
    float3 c = q.color;
    if (q.material == 21)
        c = tile4(facades, c.xy, int(round(c.z)) % 4);
    if (q.material == 33)
        c = shopfront(arcade, c);
    return half4(half3(saturate(c * q.shade)), 1);
}

// Store the nearest surface of translucent rivals first. Their hidden
// wheels and panels cannot build up opacity through the body.
fragment half4 ghostMask(SceneOut q [[stage_in]]) {
    return half4(0);
}
fragment half4 ghostColor(SceneOut q [[stage_in]], constant Frame &f [[buffer(1)]]) {
    float3 eye = f.eye - q.p;
    float alpha = mix(.125, .47, smoothstep(2., 16., length(q.p - f.player)));
    float rim = powr(1. - saturate(abs(dot(normalize(eye), normalize(q.n)))), 3.f);
    float3 lit = q.c * (.62 + .36 * abs(dot(q.n, f.sun))) + float3(.02, .067, .094);
    return half4(half3(lit + rim * float3(.31, .43, .52)), half(alpha + rim * .19));
}
