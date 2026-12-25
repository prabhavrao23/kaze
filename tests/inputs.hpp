#pragma once
#include <cassert>
// Exercise the actual bindings via a writable GameController snapshot. No pairing required.
int checkInputs() {
    GCController *virtualPad = [GCController controllerWithExtendedGamepad];
    auto pad = virtualPad.extendedGamepad;
    auto tap = [&](GCControllerButtonInput *b) {
        [b setValue:1];
        controls.sample(pad);
        [b setValue:0];
        controls.sample(pad);
    };
    auto key = [&](int k) {
        controls.key(k, true);
        controls.key(k, false);
    };
    assert(pad);
    auto initial = selection(game);
    restoreSelection(game, @[@(E92), @1, @(ringTrack), @3, @1, @1, @1, @(Coast)]);
    assert(game.car == E92 && game.mode == 1 && game.track == ringTrack && game.laps == 3 &&
           game.cockpit && game.muted && game.showTiming);
    NSMutableArray *defaults = [NSMutableArray array];
    for (int n : initial) [defaults addObject:@(n)];
    restoreSelection(game, defaults);
    assert(selection(game) == initial);
    game.car = E92;
    auto faster = game.spec().vmax;
    key(11);
    assert(!game.boosted && game.spec().vmax < faster);
    tap(pad.leftShoulder);
    assert(game.boosted && game.spec().vmax == faster);
    game.car = RS;
    [pad.rightThumbstick setValueForXAxis:1 yAxis:0];
    controls.sample(pad);
    float swept = 0;
    for (int i = 0; i < 375; i++) {
        float prev = game.showroom;
        game.tick(1.f / 120);
        swept += wrap(game.showroom - prev);
    }
    assert(swept > 2 * kPi && game.screen == Garage);
    [pad.rightThumbstick setValueForXAxis:0 yAxis:0];
    controls.sample(pad);
    float stopped = game.showroom;
    game.tick(1.f / 120);
    assert(game.showroom == stopped);
    tap(pad.rightShoulder);
    assert(game.inspecting);
    key(126);
    assert(game.showroom > 1);
    key(124);
    assert(game.car == Miata && game.inspecting);
    key(125);
    key(123);
    assert(game.car == RS && game.showroom == 0);
    tap(pad.buttonB);
    assert(!game.inspecting && game.screen == Garage);
    key(8);
    assert(game.inspecting);
    key(36);
    assert(!game.inspecting && game.screen == Garage);
    key(3);
    assert(game.showFPS);
    key(3);
    assert(!game.showFPS);
    if (pad.rightThumbstickButton) {
        tap(pad.rightThumbstickButton);
        assert(game.showFPS);
        tap(pad.rightThumbstickButton);
        assert(!game.showFPS);
    }
    assert(game.vsync);
    for (int mode : {0, 1, 2}) {
        game.mode = mode;
        game.row = Game::syncRow;
        key(124);
        assert(!game.vsync && game.screen == Garage && game.metric);
        game.start();
        assert(!game.vsync);
        if (mode == 1) {
            key(48);
            assert(game.showTiming);
            if (pad.buttonOptions) tap(pad.buttonOptions);
            else key(48);
            assert(!game.showTiming);
        }
        game.act(Back);
        game.row = game.pauseSyncRow();
        tap(pad.buttonA);
        assert(game.vsync && game.screen == Pause && !game.showFPS);
        key(123);
        assert(!game.vsync);
        key(124);
        assert(game.vsync);
        game.row = game.pauseRows() - 3;
        game.act(Confirm);
        assert(game.screen == Pause && game.showFPS);
        game.act(Left);
        assert(!game.showFPS);
        game.row = game.pauseRows() - 1;
        game.act(Confirm);
        assert(game.screen == Garage);
    }
    game.mode = 0;
    game.track = Coast;
    assert(motor.loadRecordings());
    for (auto &engine : motor.recordings)
        for (auto &clip : engine) {
            long long power = 0;
            for (int v : clip)
                power += (long long)v * v;
            assert(power / Motor::frames > 100000);
        }
    for (int car = 0; car < CarCount; car++) {
        game.car = car;
        for (bool manual : {false, true}) {
            game.manual[car] = manual;
            game.start();
            game.speed = 15;
            controls.sample(pad);
            tap(pad.buttonB);
            assert(game.gear == (manual ? 1 : 2));
            if (manual) {
                game.speed = 9;
                [pad.leftShoulder setValue:1];
                [pad.rightTrigger setValue:1];
                controls.sample(pad);
                for (int j = 0; j < 24; j++)
                    game.tick(1.f / 120);
                assert(game.speed > 9 && game.gear == 1 && game.shift == 0);
                tap(pad.buttonB);
                float before = game.speed;
                for (int j = 0; j < 35; j++)
                    game.tick(1.f / 120);
                assert(game.in.clutch && game.speed > before && game.gear == 2);
                [pad.rightTrigger setValue:0];
                controls.sample(pad);
                game.speed = 9;
            }
            assert(game.gear == 2);
            if (!manual)
                assert(game.overrideTime > 3);
            tap(pad.buttonX);
            assert(game.gear == 1);
            [pad.leftShoulder setValue:0];
            controls.sample(pad);
            key(14);
            assert(game.gear == (manual ? 1 : 2));
            if (manual) {
                controls.key(56, true);
                controls.key(13, true);
                controls.sample(pad);
                float before = game.speed;
                for (int j = 0; j < 32; j++)
                    game.tick(1.f / 120);
                assert(game.in.clutch && game.gear == 1 && game.speed > before);
                controls.key(13, false);
                controls.sample(pad);
                key(14);
                assert(game.gear == 2);
                controls.key(56, false);
                key(12);
                assert(game.gear == 2);
                controls.key(56, true);
            }
            key(12);
            assert(game.gear == 1);
            controls.key(56, false);
        }
    }
    [pad.rightTrigger setValue:.84];
    [pad.leftThumbstick setValueForXAxis:-.73 yAxis:0];
    controls.sample(pad);
    assert(game.in.gas > .8 && game.in.turn < -.6);
    [pad.rightTrigger setValue:0];
    [pad.leftTrigger setValue:1];
    controls.sample(pad);
    assert(game.in.brake == 1 && game.in.gas == 0);
    tap(pad.buttonY);
    assert(game.cockpit);
    auto direction = [&](float x, float y) {
        [pad.dpad setValueForXAxis:x yAxis:y];
        controls.sample(pad);
        [pad.dpad setValueForXAxis:0 yAxis:0];
        controls.sample(pad);
    };
    direction(1, 0);
    assert(game.showFPS);
    direction(1, 0);
    assert(!game.showFPS);
    direction(0, 1);
    assert(game.screen == Map);
    direction(1, 0);
    tap(pad.buttonA);
    assert(game.screen == Drive && game.track == Outback);
    controls.sample(nil);
    assert(game.screen == Pause && game.in.brake == 0);
    for (int i = 0; i < 4; i++)
        key(125);
    assert(game.row == 4);
    key(124);
    assert(game.traffic == 3);
    auto heavy = game.bots.size();
    key(124);
    assert(game.traffic == 0 && !game.bots.size());
    key(124);
    assert(game.traffic == 1);
    auto light = game.bots.size();
    key(124);
    assert(game.traffic == 2 && game.bots.size() > light && game.bots.size() < heavy);
    key(53);
    key(46);
    key(123);
    key(36);
    assert(game.screen == Drive && game.track == Coast);
    game.mode = 1;
    game.start();
    key(46);
    key(123);
    key(36);
    assert(game.track == Coast && game.bots.size() == rivals && game.countdown > 0);
    game.screen = Garage;
    game.row = 7;
    assert(game.metric && game.distanceLabel(1000) == "1.0 km");
    direction(1, 0);
    assert(!game.metric && game.distanceLabel(1609.344) == "1.0 mi");
    assert(game.distanceLabel(20832, true) == "12.94 MI");
    key(40);
    assert(game.metric);
    key(36);
    direction(0, -1);
    assert(!game.metric && game.screen == Drive);
    key(40);
    assert(game.metric);
    game.countdown = 0;
    motor.sync(game);
    assert(motor.rivalLevel > .7f && motor.rivalFrequency > 40);
    // Configure all three shift choices from the actual pause menu.
    key(53);
    tap(pad.buttonX);
    assert(game.screen == Difficulty);
    game.setting = 6;
    game.shiftMode(0);
    direction(1, 0);
    assert(game.gearbox() == 1);
    tap(pad.buttonB);
    key(53);
    assert(game.screen == Drive);
    tap(pad.buttonB);
    assert(game.gear == 2);
    key(53);
    key(45);
    assert(game.screen == Difficulty);
    game.setting = 11;
    key(124);
    assert(game.nonContact());
    key(53);
    key(53);
    game.mode = 0;
    game.car = RS;
    game.track = Freeway;
    game.start();
    [pad.leftTrigger setValue:0];
    [pad.leftThumbstick setValueForXAxis:0 yAxis:0];
    [pad.rightThumbstick setValueForXAxis:1 yAxis:0];
    controls.sample(pad);
    float total = 0;
    for (int i = 0; i < 210; ++i) {
        float old = game.orbit;
        game.tick(1.f / 120);
        total += wrap(game.orbit - old);
    }
    assert(total < -2 * kPi && game.speed == 0);
    [pad.rightThumbstick setValueForXAxis:0 yAxis:1];
    controls.sample(pad);
    game.tick(1.f / 120);
    assert(game.rearView() && game.orbit == 0 && game.elevation == 0);
    [pad.rightThumbstick setValueForXAxis:0 yAxis:0];
    controls.sample(pad);
    for (int i = 0; i < 20; i++)
        game.tick(1.f / 120);
    assert(game.rearView());
    for (int i = 0; i < 20; i++)
        game.tick(1.f / 120);
    assert(!game.rearView());
    [pad.rightThumbstick setValueForXAxis:1 yAxis:0];
    [pad.rightTrigger setValue:1];
    controls.sample(pad);
    for (int i = 0; i < 120; ++i)
        game.tick(1.f / 120);
    assert(game.speed > 6 && fabsf(game.orbit) > .6f);
    direction(0, 1);
    assert(game.screen == Map);
    [pad.rightThumbstick setValueForXAxis:.7f yAxis:.8f];
    controls.sample(pad);
    float elapsed = game.elapsed;
    for (int i = 0; i < 30; i++)
        game.tick(1.f / 120);
    assert(game.pan.x < -30 && game.pan.y > 30 && game.elapsed == elapsed);
    direction(0, 1);
    assert(game.screen == Drive);
    [pad.rightThumbstick setValueForXAxis:0 yAxis:0];
    controls.sample(pad);
    for (int i = 0; i < 100; i++)
        game.tick(1.f / 120);
    assert(game.orbit == 0 && game.elevation == 0);
    if (pad.leftThumbstickButton) {
        [pad.leftThumbstickButton setValue:1];
        controls.sample(pad);
        game.tick(1.f / 120);
        assert(game.rewinding);
        [pad.leftThumbstickButton setValue:0];
        controls.sample(pad);
    }
    controls.key(6, true);
    controls.sample(pad);
    elapsed = game.elapsed;
    for (int i = 0; i < 18; i++)
        game.tick(1.f / 120);
    assert(game.rewinding && game.elapsed < elapsed);
    controls.key(6, false);
    controls.sample(pad);
    game.tick(1.f / 120);
    assert(!game.rewinding);
    // Compare the same sustained input inside and outside the bore.
    auto power = [](float tunnel) {
        auto synth = make_unique<Motor>();
        assert(synth->loadRecordings());
        synth->volume = .75f;
        synth->car = E92;
        synth->gas = .86f;
        synth->rpm = 5800;
        synth->inTunnel = tunnel;
        float l[1024], r[1024];
        double energy = 0;
        for (int i = 0; i < 96; i++) {
            synth->render(l, r, 1024, 48000);
            if (i >= 16)
                for (int j = 0; j < 1024; j++)
                    energy += l[j] * l[j] + r[j] * r[j];
        }
        return energy;
    };
    double ratio = power(1) / power(0);
    assert(ratio > 1.1 && ratio < 5);
    fprintf(stderr, "Orbit, pan, shift menu, rewind and tunnel gain %.1f dB OK.\n", 10 * log10(ratio));
    game.screen = Garage;
    game.inspecting = false;
    game.row = game.volumeRow();
    game.setVolume(100);
    for (int n = 0; n < 10; ++n)
        game.act(Left);
    assert(game.volume == 50);
    game.screen = Pause;
    game.row = 3;
    game.act(Right);
    assert(game.volume == 55);
    game.act(Confirm);
    assert(game.muted);
    game.screen = Drive;
    motor.sync(game);
    assert(motor.volume == 0);
    game.act(Mute);
    motor.sync(game);
    assert(fabsf(motor.volume - .451f) < .0001f);
    game.setVolume(0);
    motor.sync(game);
    assert(motor.volume == 0);
    game.setVolume(100);
    fprintf(stderr, "Volume bar, pause adjustment, mute and mixer gain OK.\n");
    // Render locally without opening a speaker or requiring a connected pad.
    for (int car = 0; car < CarCount; car++) {
        game.car = car;
        game.mode = 0;
        game.start();
        game.speed = 51;
        game.rpm = 6340;
        game.in.gas = 1;
        motor.sync(game);
        float left[1024], right[1024], peak = 0, stereo = 0;
        for (int i = 0; i < 30; i++) {
            motor.render(left, right, 1024, 48000);
            for (int j = 0; j < 1024; j++) {
                assert(fabsf(left[j]) < 1 && fabsf(right[j]) < 1);
                peak = max(peak, fabsf(left[j]));
                stereo = max(stereo, fabsf(left[j] - right[j]));
            }
        }
        assert(peak > .14f && stereo > .01f);
    }
    fprintf(stderr, "Stereo audio levels OK for all engines, both sample layers.\n");
    // Check sustained throttle in 50 ms windows. A full loop covers many
    // windows, so recurring beats cannot hide inside a single peak value.
    float worst = 0;
    for (int car = 0; car < CarCount; ++car) {
        motor.car = car;
        motor.gas = 1;
        motor.mph = 132;
        motor.rough = motor.skid = motor.inTunnel = 0;
        motor.rpm = .92f * cars[car].redline;
        double sum = 0, squared = 0;
        for (int i = -12; i < 60; ++i) {
            float l[2400], r[2400];
            motor.render(l, r, 2400, 48000);
            if (i < 0) continue;
            double energy = 0;
            for (float sample : l) energy += sample * sample;
            assert(energy > 1);
            double db = 10 * log10(energy / 2400);
            sum += db;
            squared += db * db;
        }
        float deviation = sqrt(max(0., squared / 60 - sum * sum / 3600));
        assert(deviation < .6f);
        worst = max(worst, deviation);
    }
    fprintf(stderr, "High RPM sustained level deviation across all cars <= %.2f dB.\n", worst);
    game.mode = 0;
    game.track = Freeway;
    game.traffic = 0;
    game.steering = 2;
    game.braking = 1;
    [pad.rightTrigger setValue:0];
    [pad.leftThumbstick setValueForXAxis:.54f yAxis:0];
    for (int car = 0; car < CarCount; car++) {
        game.car = car;
        auto turn = [&](float speed, float brake) {
            game.start();
            game.spawn(100, 0);
            game.speed = speed;
            game.gear = game.spec().gears;
            [pad.leftTrigger setValue:brake];
            controls.sample(pad);
            float start = game.yaw;
            for (int j = 0; j < 12; j++)
                game.tick(1.f / 120);
            assert(game.steer > .55f);
            return wrap(game.yaw - game.slip - start) * 180 / kPi;
        };
        float low = turn(18, 0), mid = turn(35, 0), fast = turn(54, 0), brake = turn(35, 1);
        assert(low > mid && mid > fast && mid > brake && brake > mid * .7f);
        if (!car)
            fprintf(stderr,
                    "Standard steering at 54%% stick over 100ms: %.2f / %.2f / %.2f degrees, full braking "
                    "mid-speed %.2f.\n",
                    low, mid, fast, brake);
    }
    fprintf(stderr, "Bindings OK on keyboard and simulated extended gamepad, all cars and all "
                    "gearboxes. Traffic, travel, camera, analog triggers, steering and disconnect OK.\n");
    return 0;
}
