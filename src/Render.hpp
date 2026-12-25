#pragma once
#include "Display.hpp"
struct Frame {
    M camera, shadow;
    V eye, right, vertical, front, sun, player, axis, drive, controls, quality, conditions;
};
M viewed(V eye, V x, V y, V z, bool persp) {
    M a;
    a.columns[0] = {x.x, x.y, x.z, -simd_dot(eye, x)};
    a.columns[1] = {y.x, y.y, y.z, -simd_dot(eye, y)};
    // Infinite reversed Z for the view only. A conventional .069 m projection
    // loses ~22 cm at 500 m, enough to alternate between a window and a wall.
    // Near / distance keeps floating-point precision out to the skyline.
    a.columns[2] = persp ? F{0, 0, 0, .069f} : F{z.x, z.y, z.z, -simd_dot(eye, z)};
    a.columns[3] = persp ? F{z.x, z.y, z.z, -simd_dot(eye, z)} : F{0, 0, 0, 1};
    return simd_transpose(a);
}
struct Render {
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> scene, sky, shadow, overlay, canopy, plantShadow, finish, reflectTrees,
        reflectLand, smokeScene, ghostMask, ghostColor, lightPass;
    id<MTLDepthStencilState> depth, cameraDepth, hudDepth, smokeDepth;
    id<MTLTexture> shadeMap, zbuffer, msColor, image, skyTex, trees, grass, asphalt, reflection,
        reflectionDepth, facades, arcade, bitumen, groundTile, signs, cameraSurface, hills, lightBuffer,
        paddock;
    id<MTLBuffer> plants;
    struct FoliageBatch : Chunk {
        bool tree;
    };
    vector<FoliageBatch> plantGroups;
    // Independent mesh budgets for player bodies, the field, and civilian traffic.
    static constexpr int modelCount = 2 * CarCount + 6;
    id<MTLRenderPipelineState> modelScene, modelShadow, grassScene;
    struct Patch {
        V a, b, c, d;
        simd_float4 info;
    };
    vector<Patch> meadow;
    id<MTLBuffer> model[modelCount];
    vector<Pose> poses[modelCount], ghosts[CarCount];
    int samples = 2;
    id<MTLBuffer> scenery, moving[3], ui[3];
    Scenery land, mainland;
    id<MTLBuffer> coastBuffer, coastPlants;
    vector<FoliageBatch> coastGroups;
    int loadedTrack = -2;
    float visibility = 620;
    Mesh mesh;
    Display hud;
    Frame frame;
    size_t markerCount = 0;
    int frameNum = 0;
    float fps = 0;
    dispatch_semaphore_t available = dispatch_semaphore_create(3);
    id<MTLTexture> texture(int w, int h, bool color = false) {
        auto d = [MTLTextureDescriptor
            texture2DDescriptorWithPixelFormat:color ? MTLPixelFormatBGRA8Unorm : MTLPixelFormatDepth32Float
                                         width:w
                                        height:h
                                     mipmapped:NO];
        d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        d.storageMode = color ? MTLStorageModeShared : MTLStorageModePrivate;
        return [device newTextureWithDescriptor:d];
    }
    void setup(Game &g, id<MTLDevice> dev, NSString *shader) {
        device = dev;
        samples = [dev supportsTextureSampleCount:2] ? 2 : 1;
        queue = [device newCommandQueue];
        NSError *error = nil;
        auto library = [device newLibraryWithSource:shader options:nil error:&error];
        if (!library) {
            NSLog(@"Shader error %@", error);
            exit(2);
        }
        auto make = [&](NSString *vert, NSString *frag, bool alpha = false, bool foliage = false,
                        bool shadowOnly = false, bool finalPass = false, bool probe = false) {
            auto d = [MTLRenderPipelineDescriptor new];
            d.vertexFunction = [library newFunctionWithName:vert];
            if (!finalPass)
                d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
            if (frag) {
                d.rasterSampleCount = (shadowOnly || finalPass || probe) ? 1 : samples;
                d.alphaToCoverageEnabled = foliage && samples > 1;
                d.fragmentFunction = [library newFunctionWithName:frag];
                auto c = d.colorAttachments[0];
                if (!shadowOnly)
                    c.pixelFormat = MTLPixelFormatBGRA8Unorm;
                if ([frag isEqualToString:@"ghostMask"])
                    c.writeMask = MTLColorWriteMaskNone;
                if (alpha) {
                    c.blendingEnabled = YES;
                    c.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
                    c.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
                }
            }
            NSError *e = nil;
            auto p = [device newRenderPipelineStateWithDescriptor:d error:&e];
            if (!p) {
                NSLog(@"Pipeline %@", e);
                exit(3);
            }
            return p;
        };
        grassScene = make(@"blades", @"shade");
        modelScene = make(@"modelGeometry", @"shade");
        ghostMask = make(@"modelGeometry", @"ghostMask");
        ghostColor = make(@"modelGeometry", @"ghostColor", true);
        modelShadow = make(@"modelCast", nil);
        scene = make(@"geometry", @"shade");
        sky = make(@"skydome", @"skyColor");
        shadow = make(@"castShadow", nil);
        overlay = make(@"overlay", @"ink", true, false, false, true);
        lightPass = make(@"blitVertex", @"lightGather", false, false, false, true);
        finish = make(@"blitVertex", @"develop", false, false, false, true);
        canopy = make(@"plantVertex", @"leafColor", false, true);
        plantShadow = make(@"plantCast", @"leafDepth", false, false, true);
        reflectTrees = make(@"probeVertex", @"probeColor", false, false, false, false, true);
        reflectLand = make(@"reflectLand", @"reflectColor", false, false, false, false, true);
        smokeScene = make(@"spray", @"vapor", true);
        reflection = texture(512, 512, true);
        reflectionDepth = texture(512, 512);
        MTKTextureLoader *loader = [[MTKTextureLoader alloc] initWithDevice:dev];
        auto getTexture = [&](NSString *name) {
            NSURL *file = [NSBundle.mainBundle URLForResource:name withExtension:@"png"];
            NSError *problem = nil;
            id<MTLTexture> out =
                [loader newTextureWithContentsOfURL:file
                                            options:@{
                                                MTKTextureLoaderOptionSRGB : @NO,
                                                MTKTextureLoaderOptionGenerateMipmaps : @YES,
                                                MTKTextureLoaderOptionOrigin : MTKTextureLoaderOriginTopLeft
                                            }
                                              error:&problem];
            if (!out) {
                NSLog(@"Texture %@ unavailable: %@", name, problem);
                exit(4);
            }
            return out;
        };
        skyTex = getTexture(@"southernSky");
        trees = getTexture(@"australia");
        grass = getTexture(@"verge");
        asphalt = getTexture(@"asphalt");
        facades = getTexture(@"facades");
        arcade = getTexture(@"arcade");
        hills = getTexture(@"ranges");
        paddock = getTexture(@"paddock");
        signs = getTexture(@"signs");
        bitumen = getTexture(@"bitumen");
        groundTile = getTexture(@"ground");
        auto dd = [MTLDepthStencilDescriptor new];
        dd.depthCompareFunction = MTLCompareFunctionLessEqual;
        dd.depthWriteEnabled = YES;
        depth = [device newDepthStencilStateWithDescriptor:dd];
        dd.depthCompareFunction = MTLCompareFunctionGreaterEqual;
        cameraDepth = [device newDepthStencilStateWithDescriptor:dd];
        dd.depthWriteEnabled = NO;
        smokeDepth = [device newDepthStencilStateWithDescriptor:dd];
        dd.depthCompareFunction = MTLCompareFunctionAlways;
        hudDepth = [device newDepthStencilStateWithDescriptor:dd];

        hud.setup(device);
        loadLand(g, -1);
        // Upload immutable car surfaces once. Each frame only the pose, close
        // wheel animations and the cockpit have to cross the CPU/GPU boundary.
        for (int id = 0; id < modelCount; id++) {
            Mesh source;
            if (id < 2 * CarCount) {
                previewMesh = id >= CarCount;
                Coachwork c(id % CarCount);
                c.shell(source);
                c.cabin(source);
                c.fascia(source);
                if (previewMesh) {
                    size_t start = source.verts.size();
                    c.wheels(source, 0, 0);
                    wheelTags(source, start);
                } else
                    for (auto &v : source.verts)
                        v.normal.w = 1;
                previewMesh = false;
            } else
                trafficVehicle(source, id - 2 * CarCount);
            model[id] = [device newBufferWithBytes:source.verts.data()
                                            length:source.verts.size() * sizeof(Vertex)
                                           options:MTLResourceStorageModeShared];
        }
    }
    void loadLand(Game &g, int selected) {
        loadedTrack = selected;
        if (selected < 0 && coastBuffer) {
            land = mainland;
            scenery = coastBuffer;
            plants = coastPlants;
            plantGroups = coastGroups;
            return;
        }
        land = Scenery();
        plantGroups.clear();
        land.build(g.w, selected);
        // Keep tree instances in spatial groups for the shadow and reflection passes.
        auto sector = [this](const Plant &a) {
            int ix = int(floorf((a.base.x - land.origin.x) / 84.f));
            int iz = int(floorf((a.base.z - land.origin.y) / 84.f));
            return 2 * (ix + iz * 1024) + int(a.base.w >= 4);
        };
        sort(land.plants.begin(), land.plants.end(),
             [&](const Plant &a, const Plant &b) { return sector(a) < sector(b); });
        for (int l = 0; l < land.plants.size();) {
            int end = l, key = sector(land.plants[l]);
            V lo = land.plants[l].base.xyz, hi = lo;
            while (end < land.plants.size() && sector(land.plants[end]) == key) {
                const auto &a = land.plants[end++];
                float r = a.shape.x * .5f;
                lo = simd_min(lo, a.base.xyz - v(r, .61f, r));
                hi = simd_max(hi, a.base.xyz + v(r, a.shape.y + .66f, r));
            }
            plantGroups.push_back(
                {{(hi + lo) * .5f, simd_length(hi - lo) * .5f, l, end - l}, land.plants[l].base.w < 4});
            l = end;
        }
        plants = [device newBufferWithBytes:land.plants.data()
                                     length:land.plants.size() * sizeof(Plant)
                                    options:MTLResourceStorageModeShared];
        scenery = [device newBufferWithBytes:land.vertices.data()
                                      length:land.vertices.size() * sizeof(Vertex)
                                     options:MTLResourceStorageModeShared];
        fprintf(stderr, "Terrain %.1f MB, %lu chunks\n", scenery.length / 1e6, land.chunks.size());
        vector<Vertex>().swap(land.vertices);
        vector<Plant>().swap(land.plants);
        vector<Mesh>().swap(land.bins);
        if (selected < 0) {
            mainland = land;
            coastBuffer = scenery;
            coastPlants = plants;
            coastGroups = plantGroups;
        }
    }
    bool inFrustum(V delta, float radius) const {
        // Both edge planes for each axis, including wide cockpit FOVs.
        float z = simd_dot(delta, frame.front);
        if (z < -radius)
            return false;
        for (V axis : {frame.right, frame.vertical}) {
            float t = simd_length_squared(axis);
            if (fabsf(simd_dot(delta, axis)) > z * t + radius * sqrtf(t * (1 + t)))
                return false;
        }
        return true;
    }
    void drawPlants(id<MTLRenderCommandEncoder> enc, float limit, int vertices) {
        [enc setVertexBuffer:plants offset:0 atIndex:0];
        [enc setFragmentTexture:trees atIndex:3];
        [enc setFragmentTexture:grass atIndex:4];
        for (auto &group : plantGroups) {
            bool camera = limit > 400, probe = limit == 120;
            if (probe && !group.tree)
                continue;
            float reach = camera && !group.tree ? 123 + frame.quality.x * 33 : limit;
            V delta = group.mid - (probe ? frame.player : frame.eye);
            float d = simd_length(delta) - group.radius;
            if (d > reach || (camera && !inFrustum(delta, group.radius)))
                continue;
            int count = d > (group.tree ? 82.f : 32.f) ? 6 : vertices;
            [enc drawPrimitives:MTLPrimitiveTypeTriangle
                    vertexStart:0
                    vertexCount:count
                  instanceCount:group.n
                   baseInstance:group.first];
        }
    }
    void updateReflections(id<MTLCommandBuffer> cb) {
        // A small upward-facing paraboloid captures nearby trees for clear coat and glass.
        auto d = [MTLRenderPassDescriptor renderPassDescriptor];
        d.depthAttachment.texture = reflectionDepth;
        d.depthAttachment.loadAction = MTLLoadActionClear;
        d.depthAttachment.clearDepth = 1;
        d.depthAttachment.storeAction = MTLStoreActionDontCare;
        d.colorAttachments[0].texture = reflection;
        d.colorAttachments[0].loadAction = MTLLoadActionClear;
        d.colorAttachments[0].storeAction = MTLStoreActionStore;
        d.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
        auto enc = [cb renderCommandEncoderWithDescriptor:d];
        [enc setFragmentTexture:facades atIndex:7];
        [enc setFragmentTexture:arcade atIndex:8];
        [enc setDepthStencilState:depth];
        [enc setRenderPipelineState:reflectTrees];
        [enc setVertexBytes:&frame length:sizeof(frame) atIndex:1];
        drawPlants(enc, 120, 6);
        if (frame.quality.x >= 2) {
            [enc setRenderPipelineState:reflectLand];
            [enc setVertexBuffer:scenery offset:0 atIndex:0];
            for (auto &chunk : land.chunks)
                if (simd_distance(chunk.mid, frame.player) < chunk.radius + 74)
                    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:chunk.first vertexCount:chunk.n];
        }
        [enc endEncoding];
    }
    // Expand a short ribbon into individual grass blades on the GPU. Each seed
    // belongs to a fixed segment, so the verge stays put while the camera moves.
    void verges(Game &g) {
        meadow.clear();
        if (!g.quality || g.hit.r == City)
            return;
        int id = g.hit.r;
        auto &r = g.w.roads[id];
        bool event = id >= RouteCount;
        int n = int((24 + g.quality * 13) / r.step), start = int(g.hit.d / r.step);
        for (int j = -n; j <= n; j++) {
            int i = r.ix(start + j), k = r.ix(i + 1);
            P p = r.pts[i];
            if (simd_dot(p - xz(frame.eye), xz(frame.front)) < -11)
                continue;
            if (!event && g.w.nearPoint(p, -1, id).dist < r.w + 15)
                continue;
            bool bend = fabsf(r.curve[i]) > .0038 || fabsf(r.curve[r.ix(i + 5)]) > .005 ||
                        fabsf(r.curve[r.ix(i - 5)]) > .005;
            for (float sign : {-1.f, 1.f}) {
                if (event && bend && id != ringTrack && r.curve[i] * sign < 0)
                    continue;
                float edge = r.w + (event ? (bend ? 1.51 : .48) : 1.28);
                float width = event ? r.w + 5.81f - edge : 3.18f;
                auto at = [&](int t, float width) {
                    return ground(r.pts[t] + side(r.tan[t]) * sign * (edge + width), event ? -.044f : -.303f);
                };
                V a = at(i, 0), b = at(k, 0), c = at(i, width), d = at(k, width);
                if (!event && shoreDistance(xz(c)) < -3)
                    continue;
                float height = event ? (id == ringTrack ? .225f : .167f) : .47f;
                meadow.push_back({a,
                                  b,
                                  c,
                                  d,
                                  {float(i * 2 + (sign > 0)), height,
                                   id == Downs || id == Outback ? 1.f : 0.f, id == Outback ? .28f : 1.f}});
            }
        }
    }
    void prep(Game &g, float aspect) {
        auto &m = mesh;
        m.verts.clear();
        for (auto &group : ghosts)
            group.clear();
        for (auto &group : poses)
            group.clear();
        markerCount = 0;
        m.frame();
        bool garage =
            g.screen == Garage || ((g.screen == Help || g.screen == Difficulty) && g.returnTo == Garage);
        int desired = (!garage && g.mode && g.circuit()) ? g.track : -1;
        if (loadedTrack != desired)
            loadLand(g, desired);
        const int sizes[] = {1536, 2048, 3072, 4096};
        const float ranges[] = {412, 530, 620, 760};
        visibility = ranges[g.quality];
        if (shadeMap.width != sizes[g.quality])
            shadeMap = texture(sizes[g.quality], sizes[g.quality]);
        P location = garage ? P{coastLine(91) - 4.f, 91} : g.pos;
        float angle = garage ? -.152 : g.yaw;
        Pose t = carPose(location, angle, garage ? 0 : g.roll, garage ? 0 : g.pitch);
        V eye, target;
        float fov;
        t.o.y += garage ? .012f
                        : (g.hit.dist > g.w.roads[g.hit.r].w + .8f ? (g.circuit() ? -.156f : -.29f)
                                                                   : -.077f + g.lift(g.hit.r));
        bool interior = g.cockpit && !garage && !g.rearView() && fabsf(g.orbit) + fabsf(g.elevation) < .01f;
        float rush = garage ? 0 : smooth((fabsf(g.speed) - 9.f) / 86.f);
        if (garage) {
            V offset = v(-4.78f + .25f * sinf(g.time * .23), 1.75, -5.84);
            float angle = g.showroom;
            offset = v(offset.x * cosf(angle) + offset.z * sinf(angle), offset.y,
                       offset.z * cosf(angle) - offset.x * sinf(angle));
            eye = t.o + offset;
            V right = unit(simd_cross(up, -offset));
            target = t.o + up * .71f - right * (aspect * .856f);
            fov = .391;
            if (g.inspecting) {
                // Keep both axles and the wing in view even at side-on angles.
                target = t.o + up * (g.spec().height * .514f);
                eye.y = t.o.y + 1.58f;
                fov = max(.254f, .432f / aspect);
            }
        } else if (interior) {
            eye = t.o - t.x * .334f + t.y * 1.116f - t.z * .16f;
            target = eye + t.z - t.y * .10f;
            fov = .69 + .084 * rush;
        } else {
            P d = dir(g.camYaw + g.orbit) * (g.rearView() ? -1.f : 1.f);

            float bob = rush * (.006f * sinf(g.time * 44) + .003f * sinf(g.time * 94));
            eye = ground(location - d * (6.82f - .61f * rush),
                         max(1.12f, 2.48f - .18f * rush + bob + g.elevation));
            if (g.tunnelBlend() > 0) {
                P normal = side(g.w.roads[g.hit.r].forward(g.hit.d));
                float width = g.w.roads[g.hit.r].w + .19f;
                float sideEye = simd_dot(xz(eye) - g.hit.pos, normal);
                eye += v3(normal) * (clamp(sideEye, -width, width) - sideEye);
            }
            target = ground(location + d * 5, .57f + .16f * rush);
            fov = .408f + .111f * rush;
            if (g.rearView())
                target.y -= .17;
        }
        V front = unit(target - eye), right = unit(simd_cross(interior ? t.y : up, front)),
          vert = simd_cross(front, right);
        if (!garage && !interior && !g.rearView()) {
            right = unit(right + vert * g.roll * .67f);
            vert = simd_cross(front, right);
        }
        V light = v(-.64, .91, -.415);
        if (desired >= RouteCount) {
            float az = (desired - RouteCount) * 1.837f;
            light = v(cosf(az), desired == ringTrack ? .896f : .78f + .25f * (desired % 4), sinf(az));
        }
        V sun = unit(light), sx = unit(simd_cross(up, -sun)), sy = simd_cross(-sun, sx);
        float reach = garage ? 33 : 86;
        V focus = t.o + front * reach * .44;
        // The circuit coordinates can be 16 km from world zero. Subtract the eye
        // before projection so close parallel panels retain millimetre depth.
        // Stabilise the light-space grid during camera movement.
        float texel = reach * 2 / shadeMap.width;
        for (V axis : {sx, sy}) {
            float coord = simd_dot(axis, focus);
            focus += axis * (roundf(coord / texel) * texel - coord);
        }
        frame = {viewed(V{}, right / (fov * aspect), vert / fov, front, true),
                 viewed(focus + sun * 170, sx / reach, sy / reach, -sun / 340.f, false),
                 eye,
                 right * fov * aspect,
                 vert * fov,
                 front,
                 sun,
                 t.o,
                 t.z,
                 v(rush, float(interior), float(garage)),
                 v(garage ? 0 : g.brakeDemand, g.speed, g.time),
                 v(g.quality, visibility, desired),
                 v(garage ? 0.f : g.tunnelBlend(), fmodf(g.hit.d, 12.f),
                   g.hit.r == City && !garage && desired < 0 ? 1.f : 0.f)};
        meadow.clear();
        if (!garage) {
            verges(g);
            auto &r = g.mode ? g.route() : g.w.roads[g.hit.r];
            float start = g.mode ? g.progress : g.hit.d;
            float sign = g.mode ? 1 : g.navDir;
            if (g.line != 2)
                for (int i = 1; i <= 36; i++) {
                    float d = floorf(start / 7) * 7 + 7 * sign * i;
                    P f = r.forward(d) * sign, s = side(f),
                      p = r.at(d) + s * (g.mode ? r.lateral(d) : -r.laneCenter());
                    const auto &guide = g.drivingLine();
                    float target = guide.target(r, d);
                    float diff = target > g.spec().vmax - .1f ? -5.f : fabsf(g.speed) - target;
                    if (g.mode) {
                        auto path = [&](float z) { return r.at(z) + side(r.forward(z)) * r.lateral(z); };
                        f = unit(path(d + 2) - path(d - 2));
                        s = side(f);
                    }
                    if (g.line == 1 && diff < -3)
                        continue;
                    C col = rgb(diff > 4 ? 0xff4336 : diff > -3 ? 0xffc327 : 0x1ddafa);
                    for (float a : {-1.f, 1.f}) {
                        auto at = [&](float x, float z) { return ground(p + s * x * a + f * z, .248); };
                        m.quad(at(0, 1.19), at(.78, -.06), at(.78, -.98), at(0, .22), col, 6);
                    }
                }
            if (g.mode) {
                int marker = g.nextMarker();
                float d = marker * g.spacing();
                P f = r.forward(d);
                for (float a : {-1.f, 1.f}) {
                    V b = ground(r.at(d) + side(f) * a * g.flagOffset());
                    V x = v3(side(f)) * a;
                    bool stripe = marker % g.lapGates() == 0;
                    m.rod(b, b + up * 5.6, .052, black, 5, 5);
                    auto point = [&](float w, float h) {
                        return b + up * h + x * (w + .072f * h) - v3(f) * (.14f * w * (1 - w));
                    };
                    C col = rgb(stripe ? 0xf6ffff : 0xc1fa21);
                    m.quad(point(0, .41), point(0, 5.62), point(.93, 5.42), point(.93, .44), col, 6);
                    for (float y : {1.1f, 2.35f, 3.6f, 4.72f})
                        for (float u : {-1.f, 1.f})
                            m.quad(point(.16, y), point(.7, y + .46 * u), point(.7, y + .21 * u),
                                   point(.38, y), black);
                }
                if (g.circuit()) {
                    V origin = ground(r.at(51), 6.36);
                    V x = v3(side(r.forward(51))), f0 = v3(r.forward(51));
                    for (int i = 0; i < 5; i++) {
                        V p = origin + x * ((i - 2) * .84) - f0 * .52;
                        if (g.countdown > 0 && i <= int((3.2 - g.countdown) * 1.77))
                            m.rod(p, p - f0 * .03, .21, rgb(0xff2419), 6, 12);
                        if (g.countdown <= 0 && g.elapsed < 2.5)
                            m.rod(p + up * .72, p + up * .72 - f0 * .03, .21, rgb(0x4fff77), 6, 12);
                    }
                }
            }
            markerCount = m.verts.size();
            for (auto &a : g.bots) {
                if (g.mode && a.d > g.finish() + 205)
                    continue;
                float d = simd_distance(location, a.pos);
                if (d > 300 || (d > 100 && simd_dot(a.pos - xz(eye), xz(front)) < 0))
                    continue;
                auto b = carPose(a.pos, a.yaw);
                b.o.y += -.078f + g.lift(a.road);
                if (g.damageMode)
                    b.crush = {a.dent.x, a.dent.y, a.damage,
                               g.mode ? cars[a.type].length : trafficSize(a.type).x};
                int commuter = g.mode ? 0 : a.type - 3;
                int type = g.mode ? a.type : commuterModels[commuter];
                float axle = type < 0 ? trafficShapes[commuter / 2].axle : cars[type].axle;
                float radius = type < 0 ? trafficShapes[commuter / 2].tire : cars[type].radius;
                float angle = copysignf(1.f, a.speed) * a.d / radius;
                b.wheels = {cosf(angle), sinf(angle), axle, radius};
                if (g.mode) {
                    constexpr int colors[] = {0x1c2c55, 0xf3f1e6, 0x3ea680, 0xfec038, 0x596782, 0x742563,
                                              0xe64e0e, 0xc21c26, 0x1c824b, 0x266ca8, 0x939ca6};
                    C tint = rgb(colors[&a - g.bots.data()]);
                    b.livery = {tint.x, tint.y, tint.z, a.brake};
                    if ((a.phased || g.nonContact()) && d < 36)
                        ghosts[a.type].push_back(b);
                    else
                        poses[CarCount + a.type].push_back(b);
                } else {
                    C tint = commuterColor(int(&a - g.bots.data()), commuter);
                    b.livery = {tint.x, tint.y, tint.z, a.brake};
                    poses[2 * CarCount + commuter].push_back(b);
                }
            }
        }
        m.frame();
        if (eye.x > 820)
            m.quad(v(1320, 0, -18000), v(1320, 0, 18000), v(18000, 0, 18000), v(18000, 0, -18000),
                   rgb(0x087992), 19);
        for (auto p : land.turbines)
            if (simd_distance(p, eye) < 665)
                windmill(m, p, g.time * .41 + p.x);
        size_t bodyStart = m.verts.size();
        if (!interior) {
            if (!garage && g.damageMode)
                t.crush = {g.dent.x, g.dent.y, g.damage, g.spec().length};
            poses[g.car].push_back(t);
            m.frame(t.o, t.x, t.y, t.z);
            Coachwork(g.car).wheels(m, garage ? -.45f : g.steer, g.wheelRotation, garage ? 0 : g.tires.angle);
        } else
            cockpitMesh(m, {eye, t.x, t.y, t.z}, g);
        for (size_t i = bodyStart; i < m.verts.size(); i++)
            m.verts[i].normal.w = 1;
        if (!garage)
            for (int i = 1; i < g.skids.size(); i++) {
                auto a = g.skids[i - 1], b = g.skids[i];
                if (simd_distance(a.p, b.p) > 2.2 || simd_distance(a.p, g.pos) > 130)
                    continue;
                m.frame();
                for (float u : {-.78f, .78f}) {
                    auto point = [](Game::Tread t, float offset) { return ground(t.p + t.s * offset, t.h); };
                    m.quad(point(a, u - .102), point(a, u + .102), point(b, u + .102), point(b, u - .102),
                           rgb(0x3d4043));
                }
            }
        hud.draw(g, aspect, fps);
        if (g.screen == Drive && g.mode == 1 && g.bots.size() == rivals) {
            // Prioritise race leaders when nameplates would overlap.
            auto order = g.standings();
            array<P, rivals> placed;
            int count = 0;
            for (int id : order) {
                if (id == rivals) continue;
                auto &b = g.bots[id];
                V delta = ground(b.pos, cars[b.type].height + .64f) - eye;
                float z = simd_dot(delta, front);
                if (b.d >= g.finish() || z < 3 || z > 72) continue;
                P p = pt(hud.W/2 + 450 * simd_dot(delta, right)/(z*fov),
                         450 - 450 * simd_dot(delta, vert)/(z*fov));
                if (p.x < 65 || p.x > hud.W - 65 || p.y < 172 || p.y > 680 ||
                    (g.showTiming && p.x < 527 && p.y < 540)) continue;
                bool clear = true;
                for (int k = 0; k < count; k++)
                    if (fabsf(placed[k].x-p.x) < 104 && fabsf(placed[k].y-p.y) < 26) clear = false;
                if (!clear) continue;
                placed[count++] = p;
                hud.rect(p.x - 48, p.y - 11, 96, 22, color(0x081423, .78));
                hud.label(g.drivers[id], p.x, p.y, 15, white, 1, .5);
            }
        }
    }
    id<MTLCommandBuffer> draw(Game &g, id<MTLTexture> dest, id<CAMetalDrawable> drawable = nil) {
        dispatch_semaphore_wait(available, DISPATCH_TIME_FOREVER);
        float aspect = float(dest.width) / dest.height;
        double scale = g.scale();
        if (g.quality < 2)
            scale *= min({1., 2560. / dest.width, 1440. / dest.height});
        NSUInteger sceneWidth = max(1L, lround(dest.width * scale));
        NSUInteger sceneHeight = max(1L, lround(dest.height * scale));
        if (zbuffer.width != sceneWidth || zbuffer.height != sceneHeight) {
            auto make = [&](MTLPixelFormat format) {
                auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                                            width:sceneWidth
                                                                           height:sceneHeight
                                                                        mipmapped:NO];
                d.storageMode = MTLStorageModeMemoryless;
                d.usage = MTLTextureUsageRenderTarget;
                d.sampleCount = samples;
                d.textureType = samples == 1 ? MTLTextureType2D : MTLTextureType2DMultisample;
                return [device newTextureWithDescriptor:d];
            };
            zbuffer = make(MTLPixelFormatDepth32Float);
            // Allocate the extra Ultra targets lazily, including a same-size
            // High -> Ultra change. The light buffer holds low-frequency data.
            cameraSurface = nil;
            lightBuffer = nil;
            auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                                                        width:sceneWidth
                                                                       height:sceneHeight
                                                                    mipmapped:NO];
            d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
            d.storageMode = MTLStorageModePrivate;
            image = [device newTextureWithDescriptor:d];
            if (samples > 1)
                msColor = make(dest.pixelFormat);
        }
        if (g.quality == 3 && !cameraSurface) {
            cameraSurface = texture(int(sceneWidth), int(sceneHeight));
            auto buffer = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                                                             width:(sceneWidth + 1) / 2
                                                                            height:(sceneHeight + 1) / 2
                                                                         mipmapped:NO];
            buffer.storageMode = MTLStorageModePrivate;
            buffer.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
            lightBuffer = [device newTextureWithDescriptor:buffer];
        }
        auto cb = [queue commandBuffer];
        int i = frameNum++ % 3;
        prep(g, aspect);
        auto upload = [&](id<MTLBuffer> __strong &b, auto &data) {
            auto bytes = sizeof(data[0]) * data.size();
            if (!b || b.length < bytes)
                b = [device newBufferWithLength:bytes + 65536 options:MTLResourceStorageModeShared];
            memcpy(b.contents, data.data(), bytes);
        };
        upload(moving[i], mesh.verts);
        upload(ui[i], hud.ui);
        updateReflections(cb);
        for (int pass = 0; pass < 2; pass++) {
            bool main = pass == 1;
            auto d = [MTLRenderPassDescriptor renderPassDescriptor];
            auto z = d.depthAttachment;
            z.texture = main ? zbuffer : shadeMap;
            z.clearDepth = main ? 0 : 1;
            z.loadAction = MTLLoadActionClear;
            z.storeAction = main ? MTLStoreActionDontCare : MTLStoreActionStore;
            if (main) {
                if (g.quality == 3) {
                    if (samples > 1) {
                        z.resolveTexture = cameraSurface;
                        z.depthResolveFilter = MTLMultisampleDepthResolveFilterMax;
                        z.storeAction = MTLStoreActionMultisampleResolve;
                    } else {
                        z.texture = cameraSurface;
                        z.storeAction = MTLStoreActionStore;
                    }
                }
                auto c = d.colorAttachments[0];
                c.texture = image;
                c.loadAction = MTLLoadActionDontCare;
                c.storeAction = MTLStoreActionStore;
                if (samples > 1) {
                    c.texture = msColor;
                    c.resolveTexture = image;
                    c.storeAction = MTLStoreActionMultisampleResolve;
                }
            }
            auto enc = [cb renderCommandEncoderWithDescriptor:d];
            [enc setDepthStencilState:main ? cameraDepth : depth];
            [enc setRenderPipelineState:main ? scene : shadow];
            [enc setVertexBytes:&frame length:sizeof(frame) atIndex:1];
            if (main) {
                [enc setFragmentBytes:&frame length:sizeof(frame) atIndex:1];
                [enc setFragmentTexture:shadeMap atIndex:0];
                [enc setFragmentTexture:skyTex atIndex:1];
                [enc setFragmentTexture:asphalt atIndex:2];
                [enc setFragmentTexture:hud.atlas atIndex:5];
                [enc setFragmentTexture:reflection atIndex:6];
                [enc setFragmentTexture:facades atIndex:7];
                [enc setFragmentTexture:arcade atIndex:8];
                [enc setFragmentTexture:bitumen atIndex:9];
                [enc setFragmentTexture:groundTile atIndex:10];
                [enc setFragmentTexture:signs atIndex:11];
                [enc setFragmentTexture:paddock atIndex:13];
            }
            [enc setVertexBuffer:moving[i] offset:0 atIndex:0];
            size_t skip = main ? 0 : markerCount;
            [enc drawPrimitives:MTLPrimitiveTypeTriangle
                    vertexStart:skip
                    vertexCount:mesh.verts.size() - skip];
            [enc setVertexBuffer:scenery offset:0 atIndex:0];
            for (auto &c : land.chunks) {
                V delta = c.mid - frame.eye;
                float dist = simd_length(delta);
                if (dist > c.radius + (main ? visibility : 197))
                    continue;
                if (main && !inFrustum(delta, c.radius))
                    continue;
                [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:c.first vertexCount:c.n];
            }
            if (main && !meadow.empty()) {
                [enc setRenderPipelineState:grassScene];
                size_t batch = 4096 / sizeof(Patch);
                for (size_t start = 0; start < meadow.size(); start += batch) {
                    size_t n = min(batch, meadow.size() - start);
                    [enc setVertexBytes:meadow.data() + start length:n * sizeof(Patch) atIndex:0];
                    [enc drawPrimitives:MTLPrimitiveTypeTriangle
                            vertexStart:0
                            vertexCount:3 * (g.quality == 3   ? 1200
                                             : g.quality == 2 ? 660
                                                              : 270)
                          instanceCount:n];
                }
            }
            [enc setRenderPipelineState:main ? modelScene : modelShadow];
            for (int j = 0; j < modelCount; j++) {
                auto &group = poses[j];
                // Keep every visible car for the colour pass, but skip distant
                // shadows outside the sun map without erasing their poses.
                if (main && j >= CarCount)
                    erase_if(group, [&](const Pose &car) {
                        V delta = car.o - frame.eye;
                        return !inFrustum(delta, 4.5f);
                    });
                if (group.empty() ||
                    (!main && j >= CarCount && none_of(group.begin(), group.end(), [&](const Pose &car) {
                        return simd_distance_squared(car.o, frame.eye) < 181.f * 181.f;
                    })))
                    continue;
                [enc setVertexBuffer:model[j] offset:0 atIndex:0];
                constexpr size_t batch = 4096 / sizeof(Pose);
                for (size_t start = 0; start < group.size(); start += batch) {
                    size_t n = min(batch, group.size() - start);
                    [enc setVertexBytes:group.data() + start length:n * sizeof(Pose) atIndex:2];
                    [enc drawPrimitives:MTLPrimitiveTypeTriangle
                            vertexStart:0
                            vertexCount:model[j].length / sizeof(Vertex)
                          instanceCount:n];
                }
            }
            [enc setRenderPipelineState:main ? canopy : plantShadow];
            drawPlants(enc, main ? visibility : 174, main && g.quality ? 12 : 6);
            if (main) {
                [enc setRenderPipelineState:sky];
                [enc setFragmentTexture:hills atIndex:12];
                [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
                for (int phase = 0; phase < 2; phase++) {
                    [enc setRenderPipelineState:phase ? ghostColor : ghostMask];
                    for (int type = 0; type < CarCount; type++) {
                        auto &pack = ghosts[type];
                        if (pack.empty())
                            continue;
                        auto buf = model[CarCount + type];
                        [enc setVertexBuffer:buf offset:0 atIndex:0];
                        [enc setVertexBytes:pack.data() length:pack.size() * sizeof(Pose) atIndex:2];
                        [enc drawPrimitives:MTLPrimitiveTypeTriangle
                                vertexStart:0
                                vertexCount:buf.length / sizeof(Vertex)
                              instanceCount:pack.size()];
                    }
                }
                if (!g.smoke.empty() && g.screen != Garage && g.quality > 0) {
                    [enc setRenderPipelineState:smokeScene];
                    [enc setDepthStencilState:smokeDepth];
                    constexpr size_t batch = 4096 / sizeof(Game::Puff);
                    for (size_t j = 0; j < g.smoke.size(); j += batch) {
                        size_t count = min(batch, g.smoke.size() - j);
                        [enc setVertexBytes:g.smoke.data() + j length:count * sizeof(Game::Puff) atIndex:0];
                        [enc drawPrimitives:MTLPrimitiveTypeTriangle
                                vertexStart:0
                                vertexCount:6
                              instanceCount:count];
                    }
                }
            }
            [enc endEncoding];
        }
        if (g.quality == 3) {
            auto d = [MTLRenderPassDescriptor renderPassDescriptor];
            d.colorAttachments[0].texture = lightBuffer;
            d.colorAttachments[0].loadAction = MTLLoadActionDontCare;
            d.colorAttachments[0].storeAction = MTLStoreActionStore;
            auto gather = [cb renderCommandEncoderWithDescriptor:d];
            [gather setRenderPipelineState:lightPass];
            [gather setFragmentTexture:image atIndex:0];
            [gather setFragmentTexture:cameraSurface atIndex:1];
            [gather setFragmentBytes:&frame length:sizeof(frame) atIndex:1];
            [gather drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [gather endEncoding];
        }
        // Resolve the world first so motion and exposure never affect the HUD.
        auto pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = dest;
        pass.colorAttachments[0].loadAction = MTLLoadActionDontCare;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        auto enc = [cb renderCommandEncoderWithDescriptor:pass];
        [enc setRenderPipelineState:finish];
        [enc setFragmentTexture:image atIndex:0];
        [enc setFragmentTexture:g.quality == 3 ? lightBuffer : image atIndex:1];
        [enc setFragmentBytes:&frame length:sizeof(frame) atIndex:1];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [enc setRenderPipelineState:overlay];
        [enc setVertexBuffer:ui[i] offset:0 atIndex:0];
        P sz = pt(hud.W, hud.H);
        [enc setVertexBytes:&sz length:sizeof(sz) atIndex:1];
        [enc setFragmentTexture:hud.atlas atIndex:0];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:hud.ui.size()];
        [enc endEncoding];
        if (drawable)
            [cb presentDrawable:drawable];
        auto sem = available;
        [cb addCompletedHandler:^(id<MTLCommandBuffer> b) {
          dispatch_semaphore_signal(sem);
        }];
        [cb commit];
        return cb;
    }
};
