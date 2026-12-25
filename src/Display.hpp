#pragma once
#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>
#import <CoreText/CoreText.h>
#include "Cars.hpp"
using F = simd_float4;
F color(int hex, float a = 1) {
    C c = rgb(hex);
    return {c.x, c.y, c.z, a};
}
F white = color(0xffffff), lime = color(0xdfff42), mist = color(0xbfcbd2), aqua = color(0x44e4ff),
  ink = color(0x09111c), red = color(0xff5344);
P pt(float x, float y) {
    return {x, y};
}
struct Glyph {
    P uv;
    float advance;
};
struct UIVertex {
    P p, uv;
    F c;
};
struct Display {
    vector<UIVertex> ui;
    Glyph letters[2][128] = {};
    id<MTLTexture> atlas;
    static constexpr int size = 2048, b = 112;
    void setup(id<MTLDevice> device) {
        vector<uint8_t> data(size * size);
        CGColorSpaceRef gray = CGColorSpaceCreateDeviceGray();
        CGContextRef ctx = CGBitmapContextCreate(data.data(), size, size, 8, size, gray, kCGImageAlphaNone);
        CGContextSetGrayFillColor(ctx, 1, 1);
        CGContextFillRect(ctx, CGRectMake(0, 0, 64, 64));
        for (int f = 0; f < 2; f++) {
            CTFontRef font = CTFontCreateWithName(
                f ? CFSTR("AvenirNext-HeavyItalic") : CFSTR("AvenirNext-DemiBold"), 78, nullptr);
            for (int j = 32; j < 127; j++) {
                int index = j - 32 + f * 96;
                int x = index % 17 * b + 4, y = (index / 17) * b + 5;
                UniChar c = j;
                CGGlyph glyph;
                CGSize adv;
                CTFontGetGlyphsForCharacters(font, &c, &glyph, 1);
                CTFontGetAdvancesForGlyphs(font, kCTFontOrientationHorizontal, &glyph, &adv, 1);
                CGPoint p = CGPointMake(x + 10, size - y - 82);
                CTFontDrawGlyphs(font, &glyph, &p, 1, ctx);
                letters[f][j] = {pt(x, y) / size, float(adv.width)};
            }
            CFRelease(font);
        }
        auto textLine = [&](NSString *str, NSString *family, float size, float x, float y, float spacing) {
            NSFont *font = [NSFont fontWithName:family size:size] ?: [NSFont boldSystemFontOfSize:size];
            NSAttributedString *text =
                [[NSAttributedString alloc] initWithString:str
                                                attributes:@{
                                                    NSFontAttributeName : font,
                                                    NSKernAttributeName : @(spacing),
                                                    NSForegroundColorAttributeName : NSColor.whiteColor
                                                }];
            CTLineRef line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)text);
            CGContextSetTextPosition(ctx,
                                     x - CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr) * .5, y);
            CTLineDraw(line, ctx);
            CFRelease(line);
        };
        textLine(@"KAZE", @"AvenirNextCondensed-DemiBold", 127, 320, 114, 20);
        textLine(@"V I C T O R I A", @"HiraginoSans-W6", 37, 320, 226, 1);
        textLine(@"PORSCHE", @"AvenirNext-DemiBold", 74, 590, 388, 71);
        // Spare lower corner of the glyph atlas holds readable world signs.
        NSString *signs[] = {@"South Freeway", @"Gumtree Pass", @"Bay City",    @"Surf Coast",
                             @"Red Dust",      @"Sunset Downs", @"SURF SUPPLY", @"ESPRESSO",
                             @"BEACH HOUSE",   @"BAKERY",       @"BAY HOTEL",   @"FRESH MARKET"};
        for (int i = 0; i < 12; i++)
            textLine(signs[i], @"AvenirNext-Bold", i < 6 ? 41 : 34, 1610, 32 + i * 54, i < 6 ? 1 : 3);
        for (int j = 0; j < venueCount; j++)
            textLine([NSString stringWithUTF8String:circuits[j].name], @"AvenirNext-HeavyItalic", 34, 990,
                     29 + 56 * (j % 6) + 478 * (j / 6), 1.5);
        // Model lettering for the metal plaques in the garage and chase view.
        NSString *trim[] = {@"911 GT3 RS", @"MX-5",      @"HURACAN",  @"GR86",   @"SUPRA",      @"GT",
                            @"M4 CSL",     @"GT-R",      @"CORVETTE", @"R8 V10", @"F8 TRIBUTO", @"720S",
                            @"P1",         @"LaFerrari", @"CHIRON",   @"M3",     @"M4"};
        static_assert(std::size(trim) == CarCount);
        for (int i = 0; i < CarCount; ++i)
            textLine(trim[i], @"AvenirNextCondensed-BoldItalic", 27, 1920, 25 + i * 36, 1.2);
        CGContextRelease(ctx);
        CGColorSpaceRelease(gray);
        MTLTextureDescriptor *desc =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm
                                                               width:size
                                                              height:size
                                                           mipmapped:YES];
        atlas = [device newTextureWithDescriptor:desc];
        [atlas replaceRegion:MTLRegionMake2D(0, 0, size, size)
                 mipmapLevel:0
                   withBytes:data.data()
                 bytesPerRow:size];
        id<MTLCommandBuffer> cb = [[device newCommandQueue] commandBuffer];
        id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
        [blit generateMipmapsForTexture:atlas];
        [blit endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
    }
    float W, H;
    P solid = pt(32, size - 32) / size;
    void tri(P a, P b, P c, F col) {
        ui.push_back({a, solid, col});
        ui.push_back({b, solid, col});
        ui.push_back({c, solid, col});
    }
    void quad(P a, P b, P c, P d, F col) {
        tri(a, b, c, col);
        tri(c, d, a, col);
    }
    void rect(float x, float y, float w, float h, F c) {
        quad(pt(x, y), pt(x + w, y), pt(x + w, y + h), pt(x, y + h), c);
    }
    void grad(float x, float y, float w, float h, F a, F z, bool horizontal = true) {
        UIVertex tl = {pt(x, y), solid, a}, tr = {pt(x + w, y), solid, horizontal ? z : a},
                 br = {pt(x + w, y + h), solid, z}, bl = {pt(x, y + h), solid, horizontal ? a : z};
        ui.insert(ui.end(), {tl, tr, br, br, bl, tl});
    }
    void line(P a, P b, float width, F c) {
        P d = unit(side(b - a)) * (width * .5f);
        quad(a + d, b + d, b - d, a - d, c);
    }
    void ring(P p, float r, float thick, F col, float start = 0, float end = kPi * 2) {
        for (int j = 0; j < 80; j++) {
            float a = start + (end - start) * j / 80.f, da = (end - start) / 80.f;
            P x = pt(cosf(a), sinf(a)), y = pt(cosf(a + da), sinf(a + da));
            quad(p + x * r, p + y * r, p + y * (r - thick), p + x * (r - thick), col);
        }
    }
    void disk(P p, float r, F col) { ring(p, r, r, col); }
    float width(string s, float sz, int font = 0, float spacing = 0) {
        float w = 0;
        for (unsigned char c : s)
            if (c < 127)
                w += letters[font][c].advance * sz / 78 + spacing;
        return w;
    }
    void label(string s, float x, float y, float sz, F col = white, int font = 0, float align = 0,
               float spacing = 0) {
        x -= width(s, sz, font, spacing) * align;
        float k = sz / 78.f;
        for (unsigned char c : s)
            if (c < 127) {
                auto l = letters[font][c];
                P tl = pt(x - 10 * k, y - 54 * k), dx = pt(b * k, 0), dy = pt(0, b * k), u = l.uv,
                  i = pt(float(b) / size, 0), j = pt(0, float(b) / size);
                UIVertex a = {tl, u, col}, q = {tl + dx, u + i, col}, r = {tl + dx + dy, u + i + j, col},
                         z = {tl + dy, u + j, col};
                ui.insert(ui.end(), {a, q, r, r, z, a});
                x += l.advance * k + spacing;
            }
    }
    void logo(float x, float y) {
        for (int i = 0; i < 3; i++) {
            float offset = x + i * 12;
            quad(pt(offset, y + 16), pt(offset + 16, y - 16), pt(offset + 25, y - 16), pt(offset + 9, y + 16),
                 lime);
        }
        label("KAZE", x + 58, y, 43, white, 1, 0, 1);
    }
    void volumeBar(const Game &g, float x, float y, bool sel) {
        auto fg = sel ? ink : lime;
        rect(x, y - 3, 164, 6, color(0x647285, .68));
        float length = g.volume * 1.64f;
        rect(x, y - 3, length, 6, fg);
        rect(x + length - 3, y - 8, 6, 16, fg);
        label(g.muted ? "MUTE" : fmt("%d%%", g.volume), x + 231, y, 17, sel ? ink : white, 1, 1);
    }
    static constexpr float garageTop = 340, garageStep = 35, pauseTop = 289, pauseStep = 64;
    void garage(Game &g) {
        if (g.inspecting) {
            const auto &car = g.spec();
            grad(0, 0, W, 190, color(0x030912, .76), color(0x030912, 0), false);
            grad(0, H - 173, W, 173, color(0x030912, 0), color(0x030912, .86), false);
            label(car.make, 58, 49, 18, lime, 0, 0, 3);
            label(car.model, 56, 99, 48, white, 1);
            label(fmt("%02d    /    %02d", g.car + 1, CarCount), W - 59, 54, 24, white, 1, 1);
            label(g.pad ? "RB / R1    GARAGE" : "C    GARAGE", W - 59, 94, 16, white, 0, 1, 1.5);
            label("<    PREVIOUS", 58, 846, 18, white, 1);
            label("NEXT    >", W - 58, 846, 18, white, 1, 1);
            label(g.pad ? "D-PAD    Select / View       RIGHT STICK    Rotate"
                        : "Left / Right    Select car       Up / Down    Front / Rear",
                  W * .5f, 846, 18, mist, 0, .5);
            return;
        }
        grad(0, 0, W * .75, H, color(0x060e1b, .98), color(0x060e1b, 0));
        grad(0, 0, 645, H, color(0x060e1b, .87), color(0x060e1b, 0));
        grad(0, H - 228, W, 228, color(0x060d17, 0), color(0x060d17, .88), false);
        float x = 70;
        grad(0, 0, W, 168, color(0x061222, .48), color(0x061222, 0), false);
        logo(x, 64);
        label("MOTOR CLUB    /    AUSTRALIA", x + 219, 69, 13, mist, 0, 0, 2);

        label(fmt("%02d   /   %02d", g.car + 1, CarCount), W - 72, 66, 24, white, 1, 1, 2);
        for (int i = 0; i < CarCount; i++)
            rect(W - 70 - 16 * CarCount + 16 * i, 92, 12, 4, g.car == i ? lime : color(0xffffff, .46));
        rect(W - 302, 116, 232, 50, color(0x08101c, .84));
        label(g.pad ? "R3   SHOW FPS" : "F    SHOW FPS", W - 284, 141, 16, white, 1, 0, 1.3);
        rect(W - 143, 124, 64, 34, g.showFPS ? lime : color(0x4a5561, .95));
        label(g.showFPS ? "ON" : "OFF", W - 111, 141, 16, g.showFPS ? ink : white, 1, .5);
        rect(W - 302, 174, 232, 50, color(0x08101c, .84));
        label(g.pad ? "RB / R1    INSPECT" : "C    INSPECT CAR", W - 284, 199, 16, white, 1, 0, 1.3);
        label(">", W - 112, 199, 22, lime, 1, .5);
        rect(W - 302, 232, 232, 50, color(0x08101c, .84));
        label(g.pad ? "LB / L1    TUNE" : "B    TUNE", W - 284, 257, 16, white, 1, 0, 1.3);
        label(g.boosted ? "MAX" : "STOCK", W - 111, 257, 16, g.boosted ? lime : white, 1, .5);
        if (g.boosted)
            label(maxTune[g.car].basis, W - 71, 304, 14, lime, 1, 1, 1);
        if (g.pad)
            label("RIGHT STICK     ROTATE", W - 71, 330, 13, white, 0, 1, 1.3);
        auto &c = g.spec();
        label(c.make, x, 167, 21, g.row == 0 ? lime : white, 0, 0, 4);
        label(c.model, x - 4, 228, min(75.f, 493.f / width(c.model, 1, 1)), white, 1);

        label(c.engine + fmt("     /     %.0f %s", c.vmax * g.units(), g.unitName()), x, 292, 16, mist, 0, 0,
              1);
        string names[] = {"CAR",
                          "MODE",
                          g.mode ? "ROUTE" : "START",
                          g.mode ? "AI LEVEL" : "TRAFFIC",
                          "GEARBOX",
                          "GRAPHICS",
                          "VSYNC",
                          "UNITS",
                          "LAPS"};
        constexpr const char *quality[] = {"Low", "Balanced", "High", "Ultra"};
        string values[] = {c.make,
                           modes[g.mode],
                           g.route().name,
                           !g.mode       ? trafficNames[g.traffic]
                           : g.mode == 1 ? levels[g.level]
                                         : "Off",
                           fmt("%s   /   %d", g.choice(6), c.gears),
                           quality[g.quality],
                           g.vsync ? "On" : "Off",
                           g.metric ? "Kilometres   /   km/h" : "Miles   /   mph",
                           fmt("%d", g.laps)};
        for (int i = 0; i < g.rowCount(); i++) {
            float y = garageTop + i * garageStep;
            bool sel = g.row == i, disabled = (i == 3 && g.mode == 2);
            if (sel) {
                rect(x, y - 18, 465, 36, lime);
            } else
                rect(x, y + 19, 465, 1, color(0xffffff, .22));
            label(i == g.volumeRow() ? "VOLUME" : names[i], x + 19, y, 14,
                  sel        ? ink
                  : disabled ? color(0x89949d)
                             : mist,
                  0, 0, 1.8);
            if (i == g.volumeRow())
                volumeBar(g, x + 185, y, sel);
            else
                label(values[i], x + 416, y, 18, sel ? ink : disabled ? color(0x909daa) : white, 0, 1);
            if (sel) {
                label("<", x + 152, y, 23, ink, 1);
                label(">", x + 427, y, 23, ink, 1);
            }
        }
        string detail = g.mode ? courseLength(g) + "   /   " +
                                     (g.best[g.car][g.track] ? "BEST  " + clockTime(g.best[g.car][g.track])
                                      : g.mode == 1          ? "12 DRIVERS"
                                                             : "ONE LAP")
                               : courseLength(g) + "   /   " + biome[g.track] + "   /   FREE DRIVE";
        if (g.row == 5) {
            const char *info[] = {"68% SCALE   /   SHORT VIEW", "85% SCALE   /   MEDIUM VIEW",
                                  "NATIVE   /   LONG VIEW", "NATIVE   /   CONTACT SHADOWS + REFLECTIONS"};
            detail = info[g.quality];
        }
        if (g.row == Game::syncRow)
            detail = g.vsync ? "MATCH DISPLAY REFRESH RATE" : "UNCAPPED   /   SCREEN TEARING POSSIBLE";
        if (g.mode) {
            P center = pt(W - 194, H - 173);
            grad(W - 549, H - 287, 549, 251, color(0x07101f, 0), color(0x07101f, .71));
            outline(g, center, 242, 128, 3.2f, false);
            label(g.route().name, center.x, H - 81, 19, white, 1, .5);
            label(location(g), center.x, H - 57, 12, lime, 0, .5, 1.9);
        }
        label(detail, x + 3, 691, 14, mist, 0, 0, 1.6);
        rect(x, 725, 465, 68, white);
        label(g.pad ? "A / CROSS" : "RETURN", x + 22, 759, 16, ink, 0, 0, 1);
        label(g.mode ? "START EVENT  >" : "DRIVE  >", x + 441, 759, 23, ink, 1, 1);
        label(g.pad ? "X / Square    Difficulty          Y / Triangle    Controls"
                    : "N    Difficulty                 H    Controls      /      Arrows    Select",
              x, 849, 16, mist);
        if (!g.mode)
            label(g.pad ? "CONTROLLER CONNECTED" : "KEYBOARD", W - 68, 848, 14, white, 0, 1, 2);
    }
    string courseLength(Game &g) { return g.distanceLabel(g.route().length, true); }
    const char *location(Game &g) {
        return g.circuit() ? circuits[g.track - RouteCount].country : "AUSTRALIA";
    }
    void outline(Game &g, P center, float w, float h, float weight, bool markers) {
        if (markers)
            center += g.pan;
        auto &r = g.route();
        P span = r.hi - r.lo;
        float scale = min(w / span.x, h / span.y);
        auto xy = [&](P p) { return center + (p - (r.hi + r.lo) * .5f) * P{scale, -scale}; };
        int gap = max(1, r.count() / (markers ? 1600 : 450));
        for (int pass = 0; pass < 2; pass++)
            for (int i = 0; i < r.count(); i += gap) {
                P a = xy(r.pts[i]), b = xy(r.pts[i + gap >= r.count() ? 0 : i + gap]);
                P pad = unit(b - a) * .49f;
                line(a - pad, b + pad, weight + (pass ? 0 : 2.8), pass ? (markers ? aqua : white) : ink);
            }
        P start = xy(r.at(0));
        disk(start, weight + 2.6f, ink);
        disk(start, weight + 1, lime);
        if (markers) {
            for (auto &b : g.bots)
                disk(xy(b.pos), 5, red);
            P pos = xy(g.pos);
            disk(pos, 11, ink);
            disk(pos, 8, white);
            ring(xy(r.at(g.nextMarker() * g.spacing())), 10, 3, lime);
        }
    }
    void circuitMap(Game &g, bool full) {
        auto &r = g.route();
        if (full) {
            rect(0, 0, W, H, color(0x060e1b, .92));
            label(location(g), 65, 66, 17, lime, 0, 0, 3);
            label(r.name, 61, 121, 57, white, 1);
            label(courseLength(g) + "    /    " + modes[g.mode], W - 66, 90, 24, mist, 0, 1);
            outline(g, pt(W * .5f, H * .53f), W - 238, H - 305, 6, true);
            label(g.pad ? "Right stick   Pan     B / Circle   Back" : "M    Back", 65, H - 56, 18, white);
            label("NEXT CHECKPOINT", W - 62, H - 56, 14, lime, 0, 1, 2);
            return;
        }
        P c = pt(159, H - 156), f = dir(g.yaw), s = side(f);
        float scale = .53f - .13f * sat(g.speed / 85);
        auto xy = [&](P p) { return c + P{simd_dot(p - g.pos, s), -simd_dot(p - g.pos, f)} * scale; };
        disk(c, 109, color(0x071022, .41));
        ring(c, 109, 1.4, color(0xffffff, .35));
        int offset = int(g.progress / r.step);
        for (int pass = 0; pass < 2; pass++)
            for (int i = -158; i < 286; i += 2) {
                P a = xy(r.pts[r.ix(offset + i)]), b = xy(r.pts[r.ix(offset + i + 2)]);
                if (simd_distance(a, c) > 104)
                    continue;
                P pad = unit(b - a) * .45f;
                line(a - pad, b + pad, pass ? 5 : 9, pass ? aqua : ink);
            }
        for (auto &b : g.bots) {
            P p = xy(b.pos);
            if (simd_distance(p, c) < 104)
                disk(p, 3.8f, red);
        }
        P marker = xy(r.at(g.nextMarker() * g.spacing()));
        if (simd_distance(marker, c) < 101)
            ring(marker, 7, 3, lime);
        tri(c + pt(0, -13), c + pt(-9, 9), c + pt(9, 9), ink);
        tri(c + pt(0, -10), c + pt(-7, 7), c + pt(7, 7), white);
        label(r.name, c.x, H - 25, 17, white, 1, .5);
    }
    void map(Game &g, bool full) {
        if (g.mode && g.circuit()) {
            circuitMap(g, full);
            return;
        }

        float radius = 106;
        float scale = min(.12f, (W - 540.f) / 6700.f);
        P center = full ? pt((W + 464) * .5, H * .51) : pt(160, H - 155);
        if (full)
            center += g.pan;
        P f = full ? P{0, 1} : dir(g.yaw), s = side(f), reference = full ? P{-485, -165} : g.pos;
        auto xy = [&](P p) {
            P d = p - reference;
            return center + pt(simd_dot(d, s), -simd_dot(d, f)) * (full ? scale : .415f);
        };
        int active = full ? (g.mode ? g.track : g.destination) : (g.mode ? g.track : g.hit.r);
        F routeColor[RouteCount] = {color(0x6fb2ff), color(0x62d2a8), color(0xe792e3), aqua,
                                    color(0xfb8056), color(0xffc869)};
        if (full) {
            rect(0, 0, W, H, color(0x081420, .949));
            for (int z = -6300; z <= 6320; z += 26) {
                P p = xy(P{coastLine(z) + 56, float(z)}), q = xy(P{coastLine(z + 26) + 56, float(z + 26)});
                quad(p, q, pt(W, q.y), pt(W, p.y), color(0x103144));
                line(p, q, 2, color(0x40819c));
            }
            for (int i = -6; i <= 6; i++) {
                float px = xy(P{i * g.distanceUnit(), 0}).x, py = xy(P{0, i * g.distanceUnit()}).y;
                line(pt(px, 0), pt(px, H), 1, color(0xb3e1ff, .057));
                line(pt(0, py), pt(W, py), 1, color(0xb3e1ff, .057));
            }
            rect(W - 48 - scale * g.distanceUnit(), H - 49, g.distanceUnit() * scale, 3, white);
            label(g.metric ? "1 km" : "1 mi", W - 48, H - 67, 15, white, 0, 1);
        } else {
            disk(center, radius + 3, color(0x091320, .69));
            ring(center, radius + 4, 1.8, color(0xffffff, .62));
        }
        for (int pass = 0; pass < 2; pass++)
            for (int j = 0; j < RouteCount; j++) {
                if ((j == active) != pass)
                    continue;
                auto &route = g.w.roads[j];
                F tint = full ? routeColor[j] : (pass ? aqua : color(0xa4afbd));
                if (full && !pass)
                    tint.w = .64;
                for (int k = 0; k < route.count(); k += 3) {
                    P a = xy(route.pts[k]), b = xy(route.pts[(k + 3 >= route.count()) ? 0 : k + 3]);
                    if (!full && simd_distance(a, center) > radius - 3)
                        continue;
                    line(a, b, full ? (pass ? 7 : 4) : 7, tint);
                }
            }
        if (full) {
            for (const Tunnel &tunnel : tunnels) {
                auto &path = g.w.roads[tunnel.road];
                for (float d = tunnel.start; d < tunnel.end; d += 47) {
                    line(xy(path.at(d)), xy(path.at(min(d + 27, tunnel.end))), 3.4f, ink);
                }
            }
            label("DASHED    /    TUNNEL", W - 48, H - 102, 14, mist, 0, 1, 1.5);
            for (int k = 1; k < g.trail.size(); k++)
                line(xy(g.trail[k - 1]), xy(g.trail[k]), 2, lime);
            for (int j = 0; j < RouteCount; j++) {
                auto &route = g.w.roads[j];
                P a = xy(route.pts[0]);
                if (j == active)
                    ring(a, 17, 2, white);
                disk(a, 10, ink);
                disk(a, 6, routeColor[j]);
                const P offset[RouteCount] = {pt(10, -83),  pt(-92, -229), pt(-122, 1),
                                              pt(105, -27), pt(-2, 56),    pt(0, 64)};
                P tag = a + offset[j] * (scale / .12f);
                float y = tag.y;
                line(a + unit(tag - a) * 13, tag, 1.5, routeColor[j]);
                float w = width(route.name, 17, 1) + 22;
                rect(tag.x - w * .5, y - 14, w, 28, j == active ? routeColor[j] : ink);
                label(route.name, tag.x, y, 17, j == active ? ink : white, 1, .5);
            }
        }
        if (!full || g.mode)
            for (auto &b : g.bots) {
                P a = xy(b.pos);
                if (full || simd_distance(center, a) < radius)
                    disk(a, 3, g.mode ? red : white);
            }
        if (g.mode) {
            P a = xy(g.route().at(g.nextMarker() * g.spacing()));
            if (full || simd_distance(center, a) < radius)
                disk(a, 6, lime);
        }
        P a = xy(g.pos), d = full ? pt(sinf(g.yaw), -cosf(g.yaw)) : pt(0, -1);
        tri(a + d * 15, a - d * 10 + side(d) * 10, a - d * 10 - side(d) * 10, ink);
        tri(a + d * 11, a - d * 7 + side(d) * 7, a - d * 7 - side(d) * 7, lime);
        if (full) {
            rect(0, 0, 462, H, color(0x081220, .96));
            rect(461, 0, 1, H, color(0xffffff, .15));
            label("VICTORIA     /     AUSTRALIA", 49, 66, 14, mist, 0, 0, 2.1);
            label("Region map", 46, 121, 49, white, 1);
            label(g.mode ? "EVENT ROUTE" : "FAST TRAVEL", 49, 195, 15, lime, 0, 0, 2);
            for (int j = 0; j < RouteCount; j++) {
                float y = 251 + 77 * j;
                bool sel = j == active;
                auto &route = g.w.roads[j];
                if (sel)
                    rect(34, y - 35, 391, 70, routeColor[j]);
                else
                    rect(44, y + 38, 368, 1, color(0xb3dbfa, .15));
                rect(51, y - 19, 5, 38, sel ? ink : routeColor[j]);
                label(route.name, 77, y - 8, 23, sel ? ink : white, 1);
                label(biome[j], 78, y + 16, 12, sel ? ink : mist, 0, 0, 1.7);
                label(g.distanceLabel(route.length), 404, y, 17, sel ? ink : mist, 0, 1);
            }
            if (!g.mode) {
                label(g.pad ? "D-PAD L / R    Select a start" : "ARROWS    Select a start", 49, 756, 17,
                      mist);
                label(g.pad ? "A / Cross    Travel" : "RETURN    Travel", 49, 794, 18, lime);
            }
            label(g.pad ? "Right stick   Pan     B / Circle   Back" : "M    Back", 49, H - 61, 17, white);
            label("N", W - 66, 53, 16, white, 1, .5);
            tri(pt(W - 66, 76), pt(W - 58, 99), pt(W - 66, 94), white);
            tri(pt(W - 66, 76), pt(W - 74, 99), pt(W - 66, 94), mist);
        }
    }
    void liveTiming(Game &g) {
        label(g.pad ? "VIEW / CREATE    TIMING" : "TAB    LIVE TIMING", 47, 112, 13, aqua, 1);
        if (!g.showTiming || g.bots.size() != rivals) return;
        auto order = g.standings();
        float top = g.showFPS ? 174 : 137;
        rect(40, top, 432, 346, color(0x071423, .86f));
        label("DRIVER", 80, top + 18, 13, mist, 1);
        label("LAP", 199, top + 18, 13, mist, 1, .5);
        label("LAST", 339, top + 18, 13, mist, 1, 1);
        label("LIVE / FINISH", 456, top + 18, 13, aqua, 1, 1);
        for (int row = 0; row < gridSize; ++row) {
            int id = order[row];
            auto &log = g.times(id);
            bool done = log.done == g.laps;
            float y = top + 46 + row * 25;
            F c = id == rivals ? ink : white;
            if (id == rivals) rect(40, y - 12, 432, 24, lime);
            label(fmt("%02d", row + 1), 51, y, 15, c, 1);
            label(g.drivers[id], 80, y, 16, c, 1);
            label(done ? "FIN" : fmt("%d/%d", log.done + 1, g.laps), 199, y, 14, c, 0, .5);
            label(log.done ? clockTime(log.splits[log.done-1]) : "--", 339, y, 16, c, 0, 1);
            label(clockTime(done ? log.total : g.elapsed - log.total), 456, y, 17, c, 1, 1);
        }
    }
    void raceResults(Game &g) {
        auto order = g.standings();
        float x = W * .5f - 541;
        label("RACE RESULTS", x, 102, 45, white, 1);
        label(g.route().name, x + 1082, 101, 26, lime, 1, 1);
        label(fmt(g.laps == 1 ? "%d LAP    /    %s" : "%d LAPS    /    %s", g.laps, levels[g.level]), x, 150, 17, mist, 0);
        label((g.newBest ? "NEW BEST    " : "PERSONAL BEST    ") + clockTime(g.best[g.car][g.track]),
              x + 1082, 150, 18, lime, 1, 1);
        label("POS", x + 14, 204, 14, mist, 1);
        label("DRIVER", x + 75, 204, 14, mist, 1);
        label("CAR", x + 225, 204, 14, mist, 1);
        for (int j = 0; j < g.laps; j++)
            label(fmt("LAP %d", j + 1), x + 552 + 124*j, 204, 14, mist, 1, 1);
        label("BEST", x + 930, 204, 14, aqua, 1, 1);
        label("TOTAL", x + 1066, 204, 14, mist, 1, 1);
        for (int row = 0; row < gridSize; row++) {
            int id = order[row];
            auto &log = g.times(id);
            bool you = id == rivals;
            F c = you ? ink : white;
            float y = 243 + row * 42;
            rect(x, y - 20, 1082, 39, you ? lime : color(row % 2 ? 0x162838 : 0x213849, .76));
            label(fmt("%02d", row + 1), x + 16, y, 18, c, 1);
            label(g.drivers[id], x + 75, y, 19, c, 1);
            auto &model = cars[you ? g.car : g.bots[id].type];
            string name = string(model.make) + " " + model.model;
            label(name, x + 225, y, min(16.f, 202.f / width(name, 1)), c);
            for (int j = 0; j < g.laps; j++)
                label(j < log.done ? clockTime(log.splits[j]) : "--", x + 552 + 124*j, y, 17, c, 0, 1);
            label(log.done ? clockTime(log.fastest()) : "--", x + 930, y, 17, you ? ink : aqua, 1, 1);
            label(log.done == g.laps ? clockTime(log.total) : g.fieldDone ? "DNF" : "RACING",
                  x + 1066, y, 18, c, 1, 1);
        }
        label(g.pad ? "A / Cross    Retry          B / Circle    Garage" : "RETURN    Retry          ESC    Garage",
              W / 2, 793, 20, white, 0, .5);
    }
    void hud(Game &g) {
        grad(0, H - 185, W, 185, color(0x071022, 0), color(0x071022, .45), false);
        map(g, false);
        if (g.damageMode == 2)
            label(fmt("DAMAGE  %.0f%%    TIRES  %.0f%%", 100 * g.damage, 100 * (1 - g.wear)), W * .5, H - 41,
                  16, white, 1, .5);

        float x = W - 158, y = H - 146;
        P p = pt(x, y);
        disk(p, 110, color(0x071022, .38));
        float a = .8 * kPi, l = 1.4 * kPi;
        ring(p, 109, 5, color(0xffffff, .39), a, a + l);
        float u = sat(g.rpm / g.spec().redline);
        ring(p, 110, 7, u > .9 ? red : lime, a, a + l * u);
        for (int j = 0; j <= 40; j++) {
            P d = pt(cosf(a + l * j / 40), sinf(a + l * j / 40));
            line(p + d * 101, p + d * (j % 5 ? 96 : 89), 2, j > 35 ? red : white);
        }
        label(fmt("%03d", int(fabsf(g.speed) * g.units() + .5)), x, y + 3, 68, white, 1, .5);
        label(g.unitName(), x, y + 49, 14, mist, 0, .5, 2);
        label(g.speed < -.01 ? "R" : fmt("%d", g.gear), x, y - 54, 28, lime, 1, .5);
        bool ready = g.clutchRequired() && g.in.clutch;
        const char *status = ready                ? "SHIFT READY"
                             : g.stick()          ? "MANUAL"
                             : g.overrideTime > 0 ? "PADDLE"
                                                  : "AUTO";
        label(status, x, y + 79, 13, ready ? aqua : g.overrideTime > 0 ? lime : white, 0, .5, 1);
        if (g.stick() && u > .9 && g.gear < g.spec().gears)
            label(ready || !g.clutchRequired() ? "SHIFT UP" : "CLUTCH + SHIFT UP", x, y - 133, 17, lime, 1,
                  .5);
        if (g.mode) {
            grad(0, 0, W, 156, color(0x081423, .67), color(0x081423, 0), false);
            label(g.mode == 1 ? fmt("LAP   %d / %d", g.lap(), g.lapCount()) : "TIME TRIAL", 46, 43, 22, lime,
                  1);
            label(clockTime(g.elapsed - g.lapStart), 46, 86, 37, white, 1);
            if (g.mode == 1) {
                liveTiming(g);
                label("POSITION", W - 48, 36, 14, white, 0, 1, 2);
                label(fmt("%d", g.place), W - 117, 78, 58, white, 1, 1);
                label("/ 12", W - 47, 84, 28, lime, 1, 1);
                if (g.nonContact())
                    label(g.ghosting == 2 ? fmt("GHOST   %.0f S", ceilf(25 - g.elapsed)) : "GHOST ON", W - 48,
                          132, 17, aqua, 1, 1);
                if (g.grid.passFlash > 0 || g.grid.tow > .42f) {
                    label(g.grid.passFlash > 0 ? "OVERTAKE" : "SLIPSTREAM", W * .5, 109, 18, lime, 1, .5,
                          1.6);
                }
                for (float s : {-1.f, 1.f})
                    if (s < 0 ? g.grid.sideLeft : g.grid.sideRight) {
                        P c = pt(W * .5f + s * W * .265f, H * .64f);
                        tri(c + pt(11 * s, 0), c + pt(-9 * s, -20), c + pt(-9 * s, 20), red);
                    }
            } else {
                label(g.route().name, W - 48, 43, 24, white, 1, 1);
                float best = g.best[g.car][g.track];
                label(best ? "BEST   " + clockTime(best) : courseLength(g), W - 48, 81, 19, lime, 0, 1);
            }
            float distance = max(0.f, g.nextMarker() * g.spacing() - g.progress);
            bool last = g.nextMarker() == g.gates();
            label(fmt("%.0f %s", distance * (g.metric ? 1 : 1.0936133), g.metric ? "M" : "YD"), W * .5f, 41,
                  27, white, 1, .5);
            label(last ? "FINISH" : "CHECKPOINT", W * .5f, 68, 13, lime, 0, .5, 1.8);
            rect(0, 0, W, 4, color(0xffffff, .27));
            rect(0, 0, W * g.progress / g.finish(), 4, lime);
            if (g.countdown > 0)
                label(fmt("%d", int(ceilf(min(3.f, g.countdown)))), W / 2, 228, 104, white, 1, .5);
        } else {
            label(g.w.roads[g.hit.r].name, 160, H - 30, 17, white, 1, .5);
            if (g.score > 0)
                label(fmt("%d    /    %s", g.score, fabsf(g.slip) > .16 ? "DRIFT" : "SPEED"), W / 2, 98, 27,
                      lime, 1, .5);
        }
        if (g.tires.burn > .28f)
            label("BURNOUT", W / 2, H - 104, 24, lime, 1, .5);
        else if (fabsf(g.slip) > .23f)
            label(fmt("DRIFT   %.0f DEG", fabsf(g.slip) * 180 / kPi), W / 2, H - 104, 22, lime, 1, .5);
        if (g.noticeTime > 0) {
            float w = width(g.notice, 21, 1) + 52;
            rect((W - w) * .5, 126, w, 43, lime);
            label(g.notice, W * .5, 147, 21, ink, 1, .5);
        }
    }
    void draw(Game &g, float aspect, float fps) {
        ui.clear();
        H = 900;
        W = H * aspect;
        if (g.screen == Difficulty) {
            rect(0, 0, W, H, color(0x06101c, .91));
            float x = W / 2;
            label("DIFFICULTY", x - 462, 77, 51, white, 1);
            label(fmt("%s    /    %d SPEED", g.spec().model, g.spec().gears), x + 460, 82, 19, lime, 1, 1);
            for (int i = 0; i < g.settingCount; i++) {
                bool selected = g.setting == i;
                float y = 158 + 53 * i;
                F c = selected ? ink : white;
                rect(x - 468, y - 25, 936, 50, selected ? lime : color(0x364454, .43));
                label(g.labels[i], x - 446, y, 21, c);
                label(g.choice(i), x + 412, y, 22, c, 1, 1);
                if (selected) {
                    label("<", x - 28, y, 22, c, 1);
                    label(">", x + 430, y, 22, c, 1);
                }
            }
            label(g.pad ? "D-PAD    Adjust          B / Circle    Done"
                        : "ARROWS    Adjust          ESC    Done",
                  x, 812, 18, lime, 0, .5);
            label(g.pad ? "Hold L3 to rewind    /    Right stick to orbit or pan map"
                        : "Hold Z to rewind    /    M to open map",
                  x, 851, 16, mist, 0, .5);
        }
        if (g.screen == Garage)
            garage(g);
        if (g.screen == Map)
            map(g, true);
        if (g.screen == Drive)
            hud(g);
        if (g.screen == Pause || g.screen == Results || g.screen == Help) {
            rect(0, 0, W, H, color(0x06101f, .84));
            float x = W / 2;
            if (g.screen == Pause) {
                label("PAUSED", x, 168, 74, white, 1, .5);
                string options[9] = {"Resume", "Restart", "Controls",
                                     g.muted ? "Sound    Off" : "Sound    On",
                                     fmt("<    Traffic    %s    >", trafficNames[g.traffic])};
                if (g.mode == 1)
                    options[4] = g.showTiming ? "<    Live Timing    On    >" : "<    Live Timing    Off    >";
                options[g.pauseSyncRow()] = g.vsync ? "<    VSync    On    >" : "<    VSync    Off    >";
                options[g.pauseRows() - 3] = g.showFPS ? "Show FPS    On" : "Show FPS    Off";
                options[g.pauseRows() - 2] = "Difficulty";
                options[g.pauseRows() - 1] = "Garage";
                for (int i = 0; i < g.pauseRows(); i++) {
                    float y = pauseTop + i * pauseStep;
                    if (i == g.row)
                        rect(x - 204, y - 30, 408, 60, lime);
                    if (i == 3) {
                        label("Volume", x - 178, y, 22, g.row == i ? ink : white);
                        volumeBar(g, x - 53, y, g.row == i);
                    } else
                        label(options[i], x, y, 24, g.row == i ? ink : white, 0, .5);
                }
            } else if (g.screen == Results && g.mode == 1 && g.bots.size() == rivals) {
                raceResults(g);
            } else if (g.screen == Results) {
                label(g.mode == 1 ? fmt("FINISH   %d / 12", g.place) : "LAP COMPLETE", x, 235, 74, lime, 1,
                      .5);
                label(g.route().name, x, 327, 26, white, 0, .5);
                label(clockTime(g.elapsed), x, 423, 72, white, 1, .5);
                label((g.newBest ? "NEW BEST LAP    " : "FASTEST LAP    ") + clockTime(g.personalLap), x, 510,
                      23, lime, 1, .5);
                if (!g.newBest && g.best[g.car][g.track])
                    label("PERSONAL BEST    " + clockTime(g.best[g.car][g.track]), x, 560, 20, aqua, 1, .5);
                label(g.pad ? "A / Cross    Retry         B / Circle    Garage"
                            : "RETURN    Retry         ESC    Garage",
                      x, 672, 22, white, 0, .5);
            } else {
                label("CONTROLS", x, 92, 57, lime, 1, .5);
                const char *rows[][3] = {{"DRIVING", "KEYBOARD", "XBOX  /  PLAYSTATION"},
                                         {"Accelerate", "W  /  Up", "RT  /  R2"},
                                         {"Brake + reverse", "S  /  Down", "LT  /  L2"},
                                         {"Steer", "A D  /  Left Right", "Left stick"},
                                         {"Handbrake", "Space", "A  /  Cross"},
                                         {"Burnout at rest", "W + Space", "RT + A  /  R2 + Cross"},
                                         {"Clutch (if required)", "Shift", "LB  /  L1"},
                                         {"Shift up / down", "E  /  Q", "B  /  X   or   Circle  /  Square"},
                                         {"Change camera", "C", "Y  /  Triangle"},
                                         {"Look back", "V", "Right stick up or press"},
                                         {"Recover", "R", "RB  /  R1"},
                                         {"Rewind", "Hold Z", "Hold left stick press"},
                                         {"Orbit / pan map", "Controller only", "Right stick"},
                                         {"Region map", "M", "D-pad up"},
                                         {"Pause / back", "Escape", "Menu / Options"},
                                         {"Speed units", "K", "D-pad down"},
                                         {"Sound / FPS", "U  /  F", "D-pad left / right"},
                                         {"Live race timing", "Tab", "View / Create"}};
                for (int i = 0; i < int(std::size(rows)); i++)
                    for (int k = 0; k < 3; k++)
                        label(rows[i][k], x - 462 + k * 288, 151 + i * 32, 19, i ? white : aqua);
                label("Manual w/ Clutch requires a clutch press to shift. Clutch alone keeps the current "
                      "gear.",
                      x, 752, 18, mist, 0, .5);
                label(g.pad ? "B / Circle    Back" : "ESC    Back", x, 804, 23, lime, 1, .5);
            }
        }
        if (g.showFPS) {
            float x = g.screen == Drive ? 44 : W * .5f - 56, y = g.screen == Drive ? (g.mode ? 128 : 34) : 18;
            rect(x, y, 112, 36, color(0x0a121f, .81f));
            rect(x, y, 4, 36, !fps ? mist : fps >= 55 ? lime : fps >= 38 ? color(0xffcc35) : red);
            label(fps ? fmt("%.0f FPS", fps) : "-- FPS", x + 60, y + 18, 18, white, 1, .5, 1);
        }
    }
};
