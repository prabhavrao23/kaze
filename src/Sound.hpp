#pragma once
#import <AVFoundation/AVFoundation.h>
#include <atomic>
#include "Drive.hpp"
struct Motor {
    // Control values cross into the audio callback without locks or allocations.
    // Installed before the render thread starts. Crossfade independent low-
    // and high-load loops, retaining crank-synchronous pulses for gear changes.
    static constexpr unsigned frames = 16384;
    int16_t recordings[CarCount][2][frames] = {};
    bool hasAudio = false;
    float sourcePhase[2] = {0, 6543}, otherPhase = 0;
    atomic<int> rivalType{0};
    bool loadRecordings() {
        NSString *path = [NSBundle.mainBundle pathForResource:@"engines" ofType:@"pcm"];
        NSData *bank = path ? [NSData dataWithContentsOfFile:path] : nil;
        if (bank.length != sizeof(recordings))
            return false;
        memcpy(recordings, bank.bytes, sizeof(recordings));
        hasAudio = true;
        return true;
    }
    float sampleBank(int type, int layer, float &pos, float increment) {
        const auto &data = recordings[type][layer];
        unsigned k = unsigned(pos);
        float s = mixf(data[k], data[(k + 1) & (frames - 1)], pos - k);
        pos += increment;
        if (pos >= frames)
            pos -= frames;
        return s * (1.f / 32768);
    }
    atomic<float> rpm{900}, gas{0}, mph{0}, skid{0}, volume{0}, passing{0}, pan{0}, inside{0}, rough{0};
    atomic<float> rivalLevel{0}, rivalPan{0}, rivalFrequency{130};
    float rivalPhase = 0, rivalPitch = 130, rivalGain = 0, rivalBalance = 0;
    atomic<int> car{0}, burst{0}, crash{0};
    float grit = 0;
    float rev = 950, throttle = 0, master = 0, wind = 0, tire = 0, phase = 0, whine = 0;
    float sub = 0, mid = 0, high = 0, body = 0, low = 0, exhaust = 0, pop = 0, hit = 0, air = 0, wheel = 0,
          flutter = 0, filter = 0;
    atomic<float> inTunnel{0};
    float room = 0, returnL = 0, returnR = 0;
    float echo[8192] = {};
    unsigned cursor = 0;
    uint32_t seed = 756331;
    bool shifting = false, colliding = false;
    AVAudioEngine *audio;
    void sync(Game &g) {
        inTunnel = g.tunnelBlend();
        car = g.car;
        rpm = g.rpm;
        gas = g.shift > 0 ? 0 : max(g.tires.burn, g.in.gas * (1 - sat(g.brakeDemand * 1.25f)));
        rough = g.hit.r == Outback || g.hit.dist > g.w.roads[g.hit.r].w + .7f;
        mph = fabsf(g.speed) * 2.237f;
        inside = g.cockpit;
        skid = sat(fabsf(g.slip) * 2.5f + .36f * g.in.hand + g.brakeDemand * .16f) * sat(fabsf(g.speed) / 10);
        skid = max(float(skid), g.tires.spin * .92f);
        if (!shifting && g.shift > 0)
            burst = 1;
        shifting = g.shift > 0;
        if (!colliding && g.impact > 0)
            crash = 1;
        colliding = g.impact > 0;
        volume = g.screen == Drive && !g.muted && !g.rewinding ? .82f * g.volume / 100.f : 0;
        float level = 0, where = 0;
        float nearest = 0;
        for (auto &b : g.bots) {
            P d = b.pos - g.pos;
            float range = simd_length(d);
            if (g.mode == 1 && range < 26 && b.d < g.finish()) {
                float intensity = sat(1 - range / 26);
                if (intensity > nearest) {
                    nearest = intensity;
                    rivalType = b.type;
                    auto &spec = (g.boosted ? automaticCars : stockAutomaticCars)[b.type];
                    int gear = clamp(b.ratio - 1, 0, spec.gears - 1);
                    float revs = max(1220.f, spec.redline * b.speed / spec.tops[gear]);
                    float approach = simd_dot(unit(d), g.speed * dir(g.yaw) - b.speed * dir(b.yaw));
                    rivalFrequency = revs * spec.cylinders / 120 * clamp(1 + approach / 343, .78f, 1.22f);
                    rivalPan = simd_dot(unit(d), side(dir(g.yaw)));
                }
            }
            float k = sat(1 - range / 23) * sat(fabsf(g.speed - b.speed) / 25);
            if (k > level) {
                level = k;
                where = simd_dot(unit(d), side(dir(g.yaw)));
            }
        }
        rivalLevel = nearest;
        passing = level;
        pan = where;
    }
    float noise() {
        seed = 1664525u * seed + 1013904223u;
        return (int32_t)seed / 2147483648.f;
    }
    void render(float *l, float *r, int count, float sr) {
        int type = car, otherType = rivalType;
        float bore = inTunnel;
        float target = rpm, load = gas, spd = mph, squeal = skid, gain = volume, pass = passing, where = pan,
              cabin = inside, dirt = rough;
        // Calibrate the brighter loop to the principal recorded order.
        // The flat six sits near 357 Hz, the E92 trackside V8 near 285 Hz,
        // and the F82 recording carries a strong second harmonic at 414 Hz.
        static constexpr float highRatios[CarCount] = {1.26f, 1.22f, 1.58f, 1.12f, 1.47f, 1.53f,
                                                       1.65f, 1.48f, 1.55f, 1.68f, 1.47f, 1.65f,
                                                       1.43f, 1.64f, 1.58f, 1.92f, 1.82f};
        float otherPitch = rivalFrequency, otherLevel = rivalLevel, otherBalance = rivalPan;
        if (burst.exchange(0))
            pop = .7;
        if (crash.exchange(0))
            hit = 1;
        float dt = 1 / sr, rate = 48000 * dt;
        for (int i = 0; i < count; i++) {
            rev += (target - rev) * dt * 58;
            throttle += (load - throttle) * dt * 35;
            master += (gain - master) * dt * 24;
            wind += (spd / 195 - wind) * dt * 7;
            grit += (dirt - grit) * dt * 14;
            tire += (squeal - tire) * dt * 22;
            float n = noise(), other = noise();
            sub += .009f * rate * (n - sub);
            mid += .065f * rate * (n - mid);
            high += .245f * rate * (n - high);
            air += .047f * rate * (other - air);
            flutter += (n - flutter) * .002f * rate;
            float crank = rev / 60 * (1 + flutter * .046f);
            phase += crank * dt * .5f;
            phase -= floorf(phase);
            float p = phase * 2 * kPi;
            float cylinders = cars[type].cylinders;
            float fire = p * cylinders;
            float pulse =
                sinf(fire + .12 * sinf(p * 2)) + (.37f + throttle * .23f) * sinf(2 * fire + .15f * sinf(p)) +
                .32f * sinf(3 * fire + .5f) + .18f * sinf(4 * fire) + throttle * .12f * sinf(fire * 6);
            float resonance = (cylinders == 8   ? .66f
                               : cylinders == 4 ? .57f
                                                : .47f) *
                                  sinf(fire * .5f) +
                              .26f * sinf(fire * 1.5f);
            if (cylinders == 12 || cylinders == 10)
                resonance += .23f * sinf(fire * 2.5f + .18f * sinf(p));
            if (type == Mustang || type == Stingray || type == E92)
                resonance += .31f * sinf(2 * p + .21f * sinf(4 * p));
            if (cars[type].turbo)
                resonance += throttle * (.23f * high + .08f * sinf(27 * p + .24f * sinf(3 * p)));
            float engine = (pulse + resonance + .21f * sinf(p * 2)) * (.92f + .08f * sinf(p) + sub * .55f);
            body += (engine - body) * .051f * rate;
            low += (body - low) * .026f * rate;
            exhaust +=
                ((.44f * engine + .65f * body + .41f * low) - exhaust) * (.28f + throttle * .14f) * rate;
            float power = .13f + .38f * throttle + .18f * rev / 9000;
            float induction = (mid * 1.22f + high * .225f) * (.46f + .54f * fabsf(pulse));
            float mechanical =
                .108f * sinf(fire * 1.5f + .4f * sinf(p * 4)) + .075f * sinf(p * 13 + .18f * sinf(p * 7));
            float motor = tanhf((exhaust + induction + mechanical) * power * 1.45f) * .46f;
            if (hasAudio) {
                float fraction = sat(rev / cars[type].redline);
                float blend = smooth((fraction - .29f) * 1.91f + .19f * throttle);
                float normal = 24000 * dt * (1 + .028f * flutter);
                float a = sampleBank(type, 0, sourcePhase[0], normal * (.29f + fraction * 1.38f));
                float b = sampleBank(type, 1, sourcePhase[1],
                                     normal * (.11f + fraction * (highRatios[type] - .11f)));
                float real = (a * (1 - blend) + b * blend) * (1 + blend * (1 - blend) * 1.3f);
                float level = .19f + .40f * throttle + .17f * fraction;
                motor = motor * .46f + real * level;
            }
            float reflected = echo[(cursor - 1861) & 8191] + .64f * echo[(cursor - 3557) & 8191];
            // Different wall delays, cross-fed late returns and short
            // damping make the sound field expand smoothly at both portals.
            room += (bore - room) * dt * 16;
            returnL +=
                (echo[(cursor - 1261) & 8191] + .59f * echo[(cursor - 5081) & 8191] - returnL) * rate * .24f;
            returnR +=
                (echo[(cursor - 1741) & 8191] + .62f * echo[(cursor - 6833) & 8191] - returnR) * rate * .22f;
            echo[cursor] = motor + reflected * .22f + room * .138f * (returnL + returnR);
            cursor = (cursor + 1) & 8191;
            motor = motor * (1 + .28f * room) + reflected * (.16f + .15f * room) +
                    room * (returnL + returnR) * .27f;
            wheel += dt * (860 + 140 * flutter + 75 * sinf(whine));
            wheel -= floorf(wheel);
            whine += dt * 23;
            if (whine > 2 * kPi)
                whine -= 2 * kPi;
            float skidTone =
                tire * (.19f * (high - mid) + .094f * sinf(wheel * 2 * kPi) + .055f * sinf(wheel * 4 * kPi));
            float track =
                (mid * .45f + sub * .58f + high * .084f) * wind + pass * (mid * .77f + high * .155f);
            float transient =
                pop * (.42f * mid + .084f * n + .43f * body) + hit * (2.8f * sub + .72f * mid + .18f * n);
            pop *= 1 - 37 * dt;
            hit *= 1 - 12 * dt;
            float gravel = grit * min(1.f, wind * 2.6f) *
                           (.94f * sub + .37f * mid + .055f * other + .125f * fabsf(n) * high);
            float rush = wind * wind * (.67f * sub + .11f * high);
            rivalPitch += (otherPitch - rivalPitch) * dt * 17;
            rivalGain += (otherLevel - rivalGain) * dt * 13;
            rivalBalance += (otherBalance - rivalBalance) * dt * 14;
            rivalPhase += rivalPitch * dt * .5f;
            rivalPhase -= floorf(rivalPhase);
            float angle = rivalPhase * 2 * kPi;
            float rival = rivalGain * (cabin ? .062f : .113f) *
                          (.74f * sinf(2 * angle) + .41f * sinf(angle) + .36f * sinf(4 * angle) + mid * .37f);
            if (hasAudio && rivalGain > .001f) {
                float fraction =
                    sat(rivalPitch * 120 / (cars[otherType].redline * cars[otherType].cylinders));
                float r = sampleBank(otherType, 1, otherPhase, 24000 * dt * (.36f + .99f * fraction));
                rival = .52f * rival + r * rivalGain * (cabin ? .087f : .163f);
            }
            float sample = rival + motor + (1 - .61f * grit) * skidTone + track + transient + gravel + rush;
            filter += (sample - filter) * rate * (cabin ? .17f : .65f);
            float stereo = room * .187f * (returnR - returnL) + rival * rivalBalance * .69f +
                           air * (wind * .17f + wind * wind * .194f + pass * .24f + grit * wind * .14f) +
                           where * pass * mid * .5f;
            l[i] = tanhf(filter - stereo) * master;
            r[i] = tanhf(filter + stereo) * master;
        }
    }
    void start() {
        if (!loadRecordings())
            NSLog(@"Engine sample bank unavailable, using procedural fallback");
        audio = [AVAudioEngine new];
        AVAudioFormat *fmt = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:48000 channels:2];
        Motor *self = this;
        AVAudioSourceNode *src = [[AVAudioSourceNode alloc]
            initWithFormat:fmt
               renderBlock:^OSStatus(BOOL *silence, const AudioTimeStamp *ts, AVAudioFrameCount n,
                                     AudioBufferList *out) {
                 self->render((float *)out->mBuffers[0].mData, (float *)out->mBuffers[1].mData, n, 48000);
                 return noErr;
               }];
        [audio attachNode:src];
        [audio connect:src to:audio.mainMixerNode format:fmt];
        NSError *error = nil;
        if (![audio startAndReturnError:&error])
            NSLog(@"Sound unavailable: %@", error);
    }
};
