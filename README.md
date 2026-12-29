# Kaze Motor Club 3.2 · Build 19 · Australia and world circuits

An offline, single-player arcade racer for Apple silicon Macs on macOS 14 or later. The fictional region takes inspiration from coastal Victoria. Its 53.49 km of roads connect six routes. The game renders the cars, terrain and landmarks locally and blends recorded engines with synthesized mechanical sounds. The [landscape textures](assets/README.md) are bundled with the app.

## Build 19

All nine difficulties are faster. Rivals launch sooner, carry more speed through corners and accelerate earlier on exit. On Pro and Unbeatable, drivers follow more closely and pull out of the slipstream to pass when the car ahead reaches its top speed. The field runs more consistent laps on the higher settings.

On Unbeatable, a single missed apex can cost the win. Try the 911 GT3 RS at Monza with Race Ghosting on to practise against the clock. The AI sets its pace before the start and gets no catch-up boost. Player handling, assists, speed limits and lap records are unchanged.

## Build 18

Circuit Race uses Build 9's nine opponent difficulty levels. These determine start delays, acceleration, braking, corner speeds, racing lines and passing aggression. The field uses Build 9's grid spacing. Current car matching, overtaking logic, shift timing, slipstream and MAX speed targets remain in effect, so lap times can differ. Player handling and the driving line are unchanged.

## Build 17

**MAX** replaces the old percentage boost with [individual top speeds and sources](SPEEDS.md). The garage identifies estimates, test runs and factory ratings. These apply to the speed target only. The model, transmission options and handling stay the same. Previous tune selections and lap records carry over.

## Build 16

- Press **Tab** or **View / Create** to toggle live timing in Circuit Race. You can also choose **Pause → Live Timing**. Each driver has a name above their car when visible and space allows. The board shows running order, lap number, last lap and current time. At the finish, the remaining drivers finish under accelerated simulation. Results show each lap, best lap and total.
- The pointer hides during driving and returns in menus or when the window loses focus. Escape or Menu / Options pauses the game.
- The garage remembers your car, mode, course, laps, camera, timing panel and settings. Each completed lap can set your personal best even if you leave before the race ends. Pick the same car, track and tune in Time Trial to challenge it. Stock and MAX records remain separate.
- All 17 high-load engine loops now follow the crank angle. The recorded intake and exhaust texture sits over a stable pitch at steady RPM.

[Live timing](previews/timing.jpg) · [Three-lap results](previews/results.jpg)

## Build 15

Player steering, grip, drifting, acceleration and braking match Build 9 across all three modes. The current gear logic, slipstream, nine AI levels, master volume and display-aware VSync remain. Older braking and lap comparisons below describe their respective builds. Build 9 permits later braking and wider lines may still be fast.

## Build 14

Build 11 driving and braking return with the master volume slider and the VSync fix. VSync follows the display hosting the game window and updates when the display mode changes.

## Build 12

Build on your Mac with `./build.sh` and launch with `open Kaze.app`. See [Build and verify](#build-and-verify) for requirements.

**Volume** controls the whole game. Drag the bar in the garage or pause menu, or select Volume and use the arrow keys or D-pad in 5% steps. Press confirm on the pause volume row to mute or restore sound. The game remembers the level.

## Build 11

[Watch two races in 20 seconds](previews/Race-Build-11.mp4) · [Compare the braking points](RACING.md) · [See the lap tests](TESTS.md)

All 17 cars now use the same physics in Free Drive, Circuit Race and Time Trial. Brake hard on approach, ease off as you turn in, then straighten the wheel as you feed in power. The arrows follow your car’s cornering and braking limits. For a first run, try **Monza**, the **Miata** and **Full** driving line. For a faster challenge, try the **P1** at **Spa**.

All nine AI levels have changed. On Unbeatable the drivers take similar lines and give up very little pace. A single late braking point at Monza cost two positions in a controlled test. Use **Race Ghosting** to practise pure pace, then switch it off to race for position and use the slipstream.

**Lap records start fresh in Build 11.** Your Build 10 records are preserved separately because the grip and braking model changed.

## Build 10

[Watch a 12-second drive](previews/Bay-City-Build-10.mp4) with engine audio. To try this view, choose **Free Drive**, **Bay City**, **Heavy** traffic and **Ultra** graphics in the garage. Select the F8 Tributo and turn **Driving Line** off in Difficulty. Turn the camera with the right stick. The video uses a scripted drive with arranged traffic, so the cars you meet in free drive will vary.

![Bay City on Ultra](previews/city.jpg)

Distant buildings now use one exterior surface for each wall. The camera keeps much more depth precision at long range. This addresses windows flashing blank during a pan. **VSync** remains a separate display setting and defaults to On.

The city now has street-level shops, raised planting beds, railings, crossing beacons, marked turn approaches, drains, route boards and posted speeds. The route codes and speed signs are scenery in a fictional part of Victoria. Posted speeds are in km/h even when the HUD uses mph.

Six vehicle bodies share the roads in free drive, including an off-roader, a wagon and a small hatchback. Traffic uses both lanes in each direction in Bay City. All six have rotating wheels, brake lights and collision sizes matched to their shapes. The player garage still has 17 models.

[Before and after](previews/Bay-City.html) · [Traffic close-up](previews/traffic.jpg) · [Bay City from the side](previews/shops.jpg) · [Race grid](previews/grid.jpg) · [Verification](TESTS.md)

## Garage shortcuts

- **VSync** sits below Graphics in the garage and above Show FPS when paused. Use left or right, the D-pad or a click to switch it on or off. The game saves the setting immediately.
- **Show FPS** toggles the counter in the top right of the garage. Click it or press **F**. On a controller use **R3** in the garage or **D-pad Right** on the road. The pause menu has the same setting. It persists across launches.
- **Inspect Car** opens a close view. Use **C**, **RB** or **R1**. Press left or right to switch cars, up for the front or down for the rear. Turn the right stick to rotate freely. Press the same button again to exit. [View all 17 models](previews/garage.html).
- **Tune** switches between Stock and MAX. Use **B** on the keyboard or **LB / L1** on a controller. MAX is the default. Some cars have the same top speed in both tunes. The garage shows your selected limit. Rivals use the same tune and lap records are separate. [See the speed and gear tables](SPEEDS.md).

![Garage and car selection](previews/garage.jpg)

## Race the Nürburgring

1. Open **Kaze.app**. On the first garage screen, press **Down**, then **Right**. Circuit Race starts with **Nordschleife** selected. For the shorter GP course, move down to **Route** and press **Left** once.
2. Choose **AI Level** and **Laps**. Try Average to learn the course or Pro and Unbeatable for a challenge. Press **N**, **X** on Xbox or **Square** on PS5 to change assists, the driving line and race ghosting independently.
3. Select **Units** to switch between **Kilometres / km/h** and **Miles / mph**. Press **K** or **D-pad Down** while driving to switch instantly. Your choice is saved. Speed, map distances, the scale bar, car limits and the next checkpoint all update. The trackside braking boards always show metres.
4. Press **Return**, **A** or **Cross**. You start eighth in a field of twelve. Use **M** or **D-pad Up** to study the layout.

![Nordschleife race from the chase camera](previews/nordschleife.jpg)

## Start driving

Double-click **Kaze.app** and press **Return** to start on Surf Coast in the Porsche. Accelerate with **W**. Tap **A** or **D** for small steering corrections at speed. Toggle the cockpit with **C**. Press **Command F** for full screen, **Esc** to pause and **Command Q** to quit.

Use up and down in the garage to select a row, then left and right to change it. You can also click either side of a row. Press **H** for controls. Select **Garage** from the pause menu to change cars, gearbox or events.

![A drive on Surf Coast](previews/coast.jpg)

## Explore the map

Press **M** or **D-pad Up** while driving. Pan with the right stick. In free drive, use the arrows or D-pad left and right to choose a start, then **Return**, **A** or **Cross** to travel. You can also click a route in the list. Fast travel starts a fresh drive with your current car. Use **M**, **Esc**, **B** or **Circle** to cancel. The map is view-only in races.

| Route | Length | What to expect |
|---|---:|---|
| [Surf Coast](previews/lighthouse.jpg) | 13.0 km | Clifftop bends, lighthouses, beaches, sailboats and rock stacks |
| [South Freeway](previews/freeway.jpg) | 9.5 km | Four lanes, long acceleration runs, signs and overpasses |
| [Gumtree Pass](previews/highlands.jpg) | 7.6 km | Forest switchbacks, steep climbs and retaining walls |
| [Bay City](previews/city.jpg) | 3.7 km | Palm-lined boulevards, shops, crosswalks and tight turns |
| [Red Dust](previews/outback.jpg) | 8.3 km | Loose gravel, red rock and scrub, with reduced grip |
| [Sunset Downs](previews/downs.jpg) | 11.4 km | Country lanes, sweeping bends, farm sheds and turbines |

![Region map](previews/map.jpg)

**Free drive** lets you choose Off, Light, Normal or Heavy traffic in the garage or pause menu. The choice is saved locally. Follow the arrows on your current road, or turn at a junction. Yellow and red arrows warn you to slow down. The map marks seven tunnels with dashes. South Freeway, Gumtree Pass and Surf Coast have two each. Sunset Downs has one. For a quick sound check, start on South Freeway and drive straight for about 435 m.

![Inside the freeway tunnel](previews/tunnel.jpg)

### Drifting and burnouts

For a slide, steer into a bend at about 60–85 km/h, tap the handbrake, then release it and apply throttle. Steer gently against the slide to hold the angle. Ease off and unwind to regain grip. Turn traction and stability control off for more rotation. On more powerful cars, hard steering under power can also break traction with traction control off.

For a burnout, stop, select first and hold throttle and handbrake together. Release the handbrake to launch. Tire smoke and dust appear on Balanced and higher. The rear wheels, skid marks, sound and slip still respond on Low.

![M3 countersteering](previews/drift.jpg)

## Racing

**Circuit race** has 11 offline opponents and a choice of one, two or three laps. **Time trial** is a solo standing-start lap. Both modes offer the six Australian routes and ten world circuits, without street traffic. The game keeps your fastest lap for each tune, car and route. **R** returns you to your last validated checkpoint with a two-second penalty. Pass gates in order. Each checkpoint has a visible pair of flags. Drive forward between the poles or brush a pole with part of the car as you cross. Rejoining beyond the flags does not earn credit. Rewind or go back and cross the missed gate. Staying beyond it for 1.35 seconds triggers recovery after a warning. Grass adds light rolling resistance. On circuits, going more than 1.1 m beyond the edge for over 1.25 seconds adds a small speed penalty. Barrier impacts and missed checkpoints still count.

### Difficulty and assists

Open **Difficulty** in the garage or while paused with **N**, **Xbox X** or **PS5 Square**. Use up and down to select a row and left and right to change it. Press Esc, B or Circle to return. Settings save locally. Manual and clutch choices are kept separately for each car.

![Difficulty and ghosting](previews/difficulty.jpg)

| Setting | Choices and effect |
|---|---|
| Drivatar Difficulty | Tourist, New Racer, Novice, Average, Above Average, Highly Skilled, Expert, Pro and Unbeatable. Higher levels use more of the available acceleration, grip and braking. |
| Driving Assists Preset | Custom, All Assists, Assisted Steering and Braking, Easy, Medium, Hard and Ultimate. Changing one of the underlying aids sets Custom. |
| Braking | Assisted automatically slows for bends. Anti-Lock On or Off leaves the timing to you. With ABS off, braking too hard can lock the wheels. |
| Steering | Auto-Steering follows the road. Assisted blends the target line with your input. Standard gives quicker turn-in with less steering at high speed and under heavy braking. Simulation allows extra slip. |
| Traction Control | On or Off. Reduces wheelspin under power when enabled. |
| Stability Control | On or Off. Reduces power oversteer and rear rotation when enabled. |
| Shifting | Automatic, Manual or Manual w/ Clutch. See the gear counts below. |
| Driving Line | Full, Braking Only or Off on every opponent level. Cyan indicates available speed, amber warns that you are approaching the target and red calls for braking. |
| Damage & Tire Wear | None, Cosmetic or Simulation. With contact enabled, heavy direct hits can stop the car on any setting. Glancing impacts deflect the car and preserve more speed. Cosmetic adds dents. Simulation also reduces acceleration with damage and grip with tire wear. Restart to repair. |
| Rewind | On or Off. Hold Z or L3 to travel back through up to eight seconds of the current drive. Release to resume. Cars, race time, damage and gates rewind together. The countdown and results are excluded. Changing gearboxes clears the buffer. |
| Launch Control | On or Off. Reduces first-gear wheelspin during launches. |
| Race Ghosting | Off, On or First 25 Seconds. When active you pass through rivals, who fade as you approach. Overlaps stay non-contact until clear. The setting affects races only. Walls and free-drive traffic stay solid. |

![Start with ghosting](previews/ghost.jpg)

Rivals match your performance class using acceleration, braking, grip and top speed. A field may repeat a model. Each driver plans braking and exit speeds along their chosen line, checks for a clear lane and stays on one side during a pass. The pace plan has no catch-up multiplier based on the player's position. Close drafting adds acceleration during contact racing. Red side arrows indicate nearby cars.

The line and braking model draw on Driver61’s [racing line](https://driver61.com/uni/racing-line/) and [trail braking](https://driver61.com/uni/trail-braking/) lessons, plus [Stanford’s trajectory planning work](https://ddl.stanford.edu/sites/g/files/sbiybj25996/files/media/file/from_the_racetrack_to_the_road_real_time_trajectory_replanning_for_autonomous_driving_0.pdf#page=3). The spacing rules take inspiration from the [FIA touring car driving guidelines](https://api.fia.com/sites/default/files/2026_fia_touring_car_driving_standards_guidelines.pdf#page=5). Speeds and grip are tuned for an arcade game.

### World circuits

| Course | Lap length | Try this |
|---|---:|---|
| [Nürburgring Nordschleife](previews/nord-map.jpg) | 20.832 km | Learn the changing crests and braking points in Time Trial first. |
| Nürburgring GP | 5.148 km | Brake for the slow opening complex and straighten the exit. |
| Albert Park | 5.278 km | Set up the next direction change before running wide. |
| Spa-Francorchamps | 7.004 km | Carry speed through the fast bends, then brake in a straight line. |
| Monza | 5.793 km | Use the tow, leave it early and brake for the chicanes. |
| Silverstone | 5.891 km | Make small inputs through linked high-speed turns. |
| Imola | 4.909 km | Place the car for the second half of each chicane. |
| Interlagos | 4.309 km | Prioritise the exit onto the long uphill run. |
| Hungaroring | 4.381 km | Wait for a clean gap in the technical middle section. |
| [Zandvoort](previews/zandvoort.jpg) | 4.259 km | Work through the tight changes of direction between the dunes. |

The layouts are smoothed and scaled to their reference lengths. The nine GP outlines come from [Tomislav Bacinger's circuit data](https://github.com/bacinger/f1-circuits). The Nordschleife uses [JJ Ying's route data](https://github.com/JJYing/Nurburgring-Map) from a [recorded elevation trace](https://veloviewer.com/segment/5539685). The importer joins the missing section near the start line, filters the altitude samples and scales the loop to the [full official lap length](https://nuerburgring.de/info/nuerburgring/records). Scenery, pit areas, track widths, kerbs, banking and other circuits' elevations are artistic approximations. These are playable interpretations with a shared driving model. See the [GP licence](assets/CIRCUITS-LICENSE.txt) and [Nordschleife licence](assets/NORDSCHLEIFE-LICENSE.txt) distributed with the app.

## Cars and shifting

The garage has 17 cars, from the 1999 Miata and Toyota GR86 to the LaFerrari, McLaren P1 and Bugatti Chiron. The [speed reference table](SPEEDS.md) lists all 17 stock trims, units and sources. Upper gears are spaced to leave a long final pull to redline. More throttle has less effect as speed nears the limiter. The Miata defaults to Manual w/ Clutch. Other cars start in Automatic. [Photo references](REFERENCES.md) document the bodywork and lamp details.

In **Automatic**, use the shift buttons at any time. The PADDLE indicator shows when your selected gear is being held. Automatic control resumes after 3.6 seconds, at the rev limit or when braking to a stop. In **Manual**, tap a shift button. In **Manual w/ Clutch**, hold the clutch and tap upshift or downshift. Holding the clutch alone keeps the current gear, throttle and engine RPM linked to road speed. The gear number stays visible with **SHIFT READY** underneath. Each successful shift interrupts power for 95 ms. Power returns even if you keep holding the clutch. All modes block downshifts that would over-rev the engine.

| Models | Manual modes | Automatic |
|---|---:|---:|
| 1999 MX-5 | 5 | 4 |
| GR86 and GT-R | 6 | 6 |
| GR Supra | 6 | 8 |
| Mustang GT | 6 | 10 |
| M3 E92 and M4 F82 | 6 | 7 |
| M4 CSL and Corvette C8 | 8 | 8 |
| 911 GT3 RS, Huracán EVO, R8, F8, 720S, P1, LaFerrari and Chiron | 7 | 7 |

For cars with only one transmission, the shift setting changes the controls for the same gear set. Some real cars lack a clutch pedal. Gear spacing, acceleration and shift times use arcade tuning. [Speed and transmission references](SPEEDS.md) list the chosen variants.

### Engine audio

Each car has two audio layers that crossfade with RPM and throttle, plus cylinder pulses, induction and shift transients. The closest rival has a separate positional mix. Cockpit filtering, wind, tire squeal, gravel and tunnel reflections respond to the drive.

The [recording credits](assets/ENGINE-CREDITS.txt) list source clips, licenses, edits and timestamps. Variants and modifications differ. The E92 uses a trackside M3 GT2 recording and the F82 uses an M4 GTS with a modified exhaust. The Huracán and R8 use different excerpts from a Performante V10. The GR86 uses a BRZ, the Supra uses an A80, and the CSL uses a G80 M3 Competition. The other recordings may also differ by trim, generation or exhaust. The [E92](previews/e92.wav) and [F82](previews/f82.wav) examples play an RPM sweep through the game mixer and enter a tunnel towards the end. The E92 example is licensed under [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/) and the F82 under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).

## Controls

Pair an Xbox or PS5 controller in macOS Bluetooth settings or connect by USB. The game uses the first extended gamepad recognized by macOS. Use the D-pad in menus. A or Cross confirms. B or Circle goes back. Disconnecting the controller or switching away from the game pauses the drive.

| Action | Keyboard | Xbox | PS5 |
|---|---|---|---|
| Accelerate | W or Up | RT | R2 |
| Brake, hold to reverse | S or Down | LT | L2 |
| Steer | A / D or arrows | Left stick | Left stick |
| Handbrake | Space | A | Cross |
| Clutch when required | Shift | LB | L1 |
| Upshift in all modes | E | B | Circle |
| Downshift in all modes | Q | X | Square |
| Chase or cockpit | C | Y | Triangle |
| Look back | Hold V | Flick right stick up or press it | Flick right stick up or press R3 |
| Recover | R | RB | R1 |
| Speed and distance units | K | D-pad down | D-pad down |
| Difficulty in garage or pause | N | X | Square |
| Rewind | Hold Z | Hold left stick button | Hold L3 |
| Orbit 360° or pan open map | Controller only | Right stick | Right stick |
| Burnout at rest | W + Space | RT + A | R2 + Cross |
| Live race timing | Tab | View | Create |
| Region or track map | M | D-pad up | D-pad up |
| Pause | Esc | Menu | Options |
| Sound on or off | U | D-pad left | D-pad left |
| FPS while driving | F | D-pad right | D-pad right |
| FPS in the garage | F | Right stick press | R3 |
| Inspect car in garage | C | RB | R1 |
| Tune in garage | B | LB | L1 |

Flick the right stick up to glance behind for roughly a third of a second. Hold it there to keep looking back. Release to return to your previous driving view. Pushing the stick sideways cancels the glance and starts a full orbit. The map keeps its own stick controls.

![Cockpit view](previews/cockpit.jpg)

## Graphics and performance

Choose **Graphics** in the garage. High is the initial setting. High and Ultra include local reflections of the surroundings. Ultra adds contact shadows, soft highlights and additional surface detail on the road. The soft lighting pass runs at half width and height. The 3D scene and HUD stay at native resolution. The game saves the selection locally and supports native Retina resolutions. The physics update at 120 Hz. The environment and car bodies are generated for Apple's Metal renderer. The audio engine mixes sampled and synthesized sounds locally.

**VSync** is on by default. On follows the current screen’s refresh rate when the GPU can keep up. Off removes the game's frame limit. When macOS is busy presenting, Kaze renders into a separate texture and presents the newest frame as soon as a display buffer becomes available. Off can increase power consumption and may cause tearing. The monitor still has its own refresh limit. The physics rate stays the same in either mode.

[Garage setting](previews/vsync-garage.jpg) · [Pause setting](previews/vsync-pause.jpg)

| Preset | Image resolution | Terrain range | Shadow map |
|---|---|---:|---:|
| Low | 68% of the capped size | 412 m | 1536 px |
| Balanced | 85% of the capped size | 530 m | 2048 px |
| High | Native window pixels | 620 m | 3072 px |
| Ultra | Native with contact shadows, extra grass and detailed road lighting | 760 m | 4096 px |

The window and HUD stay at native size. Low and Balanced scale only the 3D scene from the window's pixel dimensions capped at 2560 × 1440. High and Ultra use the full window size. Try Balanced if a crowded grid runs slowly. The FPS counter measures frames submitted to the GPU for rendering over half-second intervals. If the game renders faster than the screen refreshes, some of these frames will be superseded before you see them. It shows dashes until the first sample. The display may refresh at a different rate.

See [test results](TESTS.md) for measured frame timing on the development M4 MacBook Air. Resolution, heat and background applications can affect performance.

## Build and verify

The app is locally signed and self-contained. To rebuild with Apple's Command Line Tools, run these commands in the project folder.

```sh
./build.sh
open Kaze.app
```

The test script compiles the gear, physics, handling, lap calibration and opponent tests, exercises a simulated controller and checks the signed app. Use `bash tests/run.sh --full` for all 2,448 race grids at the game’s 120 Hz physics rate. The graphics tests need a Mac with Metal. The last two tests open muted windows.

```sh
bash tests/run.sh
(cd .build && ../Kaze.app/Contents/MacOS/Kaze --test)
Kaze.app/Contents/MacOS/Kaze --pace
Kaze.app/Contents/MacOS/Kaze --ultra-pace
Kaze.app/Contents/MacOS/Kaze --city-check --sweep
Kaze.app/Contents/MacOS/Kaze --bay-drive
Kaze.app/Contents/MacOS/Kaze --graphics-check
open -W -n Kaze.app --args --smoke
```

Add `--jpeg` after `--test` to save space. Use `--city-check` without `--sweep` to export 11 additional driving views in the current directory.

If macOS covers the test window, use `Kaze.app/Contents/MacOS/Kaze --smoke --allow-occluded` to verify Metal completion. It reports how many frames were hidden.

The processed coordinates live in `src/Circuits.hpp`. A regular build requires no network access. To regenerate the data from the two projects linked above, use the instructions in [the converter](scripts/import_circuits.py).
