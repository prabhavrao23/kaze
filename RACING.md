# Kaze 3.2 · Build 11 race analysis

[Watch the 20-second race preview](previews/Race-Build-11.mp4) · [See all 2,448 grids](previews/Build-11-Race-Times.csv) · [Open the test notes](TESTS.md)

**Try the Miata at Monza**, with mph, the +5% tune, Standard steering and Anti-Lock On. On the right-hander about 2.5 km into the lap, start on the left, brake near 90 mph, release pressure as you turn, then aim for roughly 47 mph at the inside kerb. Expect a slightly different speed in traffic. For the faster case, take the McLaren P1 to Spa and look for the long left about 3.6 km into the lap. The reference lap in Kaze goes from about 280 to 193 km/h there.

The preview shows actual races with Unbeatable opponents and contact enabled. The Miata section starts at 0 seconds and the P1 section at 10 seconds. A test driver supplies stick and pedal inputs, with delayed starts to position it in traffic. Both sections use automatic shifting. The game rendered the video and mixed its stereo sound offline. The [audio credits](assets/ENGINE-CREDITS.txt) include Ride in Japan for the Miata and Alfisti J for the P1.

## What the recordings show

Times below are seconds from the start of each recording. Speeds come from the visible HUD. Checkpoint distances describe the flags and can differ from the distance to the tightest part of the turn. The footage shows brake lights, gears, positions and changes in speed. It does not give exact pedal pressures, tyre forces, corner radii or separate speed readings for every opponent.

### Wet race · 3.36.47 PM · mph

| Recording time | What happens |
|---|---|
| 5.80–6.45 | The red car approaches from the outside at 76 mph, then the lights come on between the 70 and 64 yard readings. It trims speed to 68 mph. |
| 6.90–9.55 | It releases, brakes briefly again near the inside flag and holds third. Speed bottoms out around 60 mph at 8.1 seconds and recovers to 65 mph. |
| 11.93–14.18 | The dark hatchback closes on the left. The two stay alongside through the approach. The red car reaches 88 mph. Auto Drive is on. |
| 14.18–16.07 | The brake lights come on at 89 yards, about 81 m to the gate. The car reaches 72 mph at 15.0, selects second by 15.4 and falls to 50 mph by 15.95. The hatchback carries a wider line and draws ahead on the brakes. |
| 16.60–19.09 | The red car clips the inside verge near 47 mph. The hatchback has room to accelerate away. The red car reaches about 61 mph in second and follows it out. |

### Fast race · 3.32.15 PM · km/h

| Recording time | What happens |
|---|---|
| 3.0–13.97 | The field runs two and three abreast. The chase car reaches 188 km/h at 7.0 seconds, 258 at 10.48 and 305 at 13.97. A car on the right gains a position as the group crests the rise. |
| 17.10–17.66 | The car sets up on the left at 311 km/h with 83 m to the checkpoint. The brake lights are on by 74 m. It drops to 280 by 17.50 and shifts from seventh to sixth. |
| 18.00–20.67 | It clips the right edge, holds roughly 262 km/h through the bend, then draws alongside cars on the right as it accelerates to 279. |
| 20.94–22.33 | The field compresses. Speed jumps from 271 to 221 in about 0.08 seconds as the cars converge. A second abrupt drop follows alongside the red car. Both look contact-related and were excluded from the clean braking estimate. Minimum speed is about 191 km/h. |
| 22.67–26.20 | The chase car holds the inside of the left while rivals stay alongside. It reaches 237 km/h by 24.33, then 270 by 26.20. The position readout updates from 11th at the previous split to seventh and then fourth. |

## What changed on the road

Free Drive, Circuit Race and Time Trial use [one handling model](src/TrackDynamics.hpp). All 17 cars have individual braking, mechanical grip and speed-dependent downforce settings. Braking uses part of the grip available for turning. Ease off as steering increases. When you apply power, opening the wheel lets you accelerate harder. The handbrake and drift controls remain available. Traffic, the racing draft, loose surfaces and assistance choices still affect a run.

The [race planner](src/Race.hpp) measures curvature and distance on the line each driver takes. It works back from each corner to schedule braking. It then works forward to estimate the speed attainable on exit. The driving line uses the selected vehicle’s limits independently of opponent level. In Free Drive it follows the left lane in the current direction.

Opponents check the space ahead, alongside and behind before moving, account for closing speed and can back out when a lane closes. A committed pass stays on its chosen side until the cars clear. The player and rivals share the slipstream calculation. The start still places you eighth, with closer staggered rows. Opponents are matched by power, braking and grip as well as top speed. Some fields repeat models, especially at the extremes. There is no catch-up boost based on race position.

### Matching the speed changes

The two reference cars and courses differ from Kaze’s. The Miata and P1 represent the slower and faster ends of the garage. These comparisons use the +5% tune, Standard steering, ABS and automatic shifting. The [test driver](tests/pilot.hpp) uses normal controls at 120 Hz. It starts the timed lap from rest. The speed readings below come from clean, solo runs. They can differ from the preview, which includes opponents and slipstream.

| Corner | Reference entry → minimum → about 2 s later | Kaze entry → minimum → 2 s later | Kaze brake point → minimum |
|---|---|---|---|
| Tight right · Miata at Monza | 88 → 47 → 61 mph | 89.7 → 47.2 → 60.1 mph | 2,499 → 2,572 m in 2.37 s |
| Fast right · P1 at Albert Park | 311 → 262 → 279 km/h | 293.5 → 252.5 → 282.2 km/h | 2,412 → 2,465 m in 0.68 s |
| Long left · P1 at Spa | 279 → 191 → 237 km/h in traffic | 279.7 → 192.5 → 235.2 km/h | 3,579 → 3,672 m in 1.44 s |

The fast right is the least exact comparison. Albert Park has a slower approach and a shorter braking phase. On a straight, full braking in the P1 took 0.308 s and 25.2 m from 311 to 280 km/h. The Miata took 1.675 s and 51.5 m from 88 to 50 mph. The comparable recordings show roughly 0.35 s and 1.76 s respectively. The wet surface in the slower recording is a pacing reference. Kaze has no separate rain simulation.

### What a missed corner costs

The [Monza test](tests/calibration.cpp) drives a 911 GT3 RS from eighth with ghosting enabled. This isolates lap pace from contact, blocking and the tow. The late run delays the brake decision by about 0.30 seconds for just the right-hander above. The cautious run uses 97% of the guide's target speeds.

| Run | Time | Finish | Peak deviation from the line in that turn |
|---|---:|---:|---:|
| Unbeatable, clean | 1:50.758 | 1st | 0.12 m |
| Unbeatable, late at one bend | 1:51.900 | 3rd | 8.85 m |
| Unbeatable, cautious | 1:51.883 | 3rd | 0.11 m |
| Average, same cautious inputs | 1:51.883 | 1st | 0.11 m |

A single error cost 1.14 seconds here. Whether a mistake costs the race depends on the bend, the gap, the car, the number of laps and what happens in traffic.

### How close the 11 opponents are

Unbeatable drivers aim for about 98% of the model's maximum speed through grip-limited bends with very little driver-to-driver variation. Lower levels brake earlier, use less of the road and accelerate later. In [99 isolated flying laps](tests/precision.cpp), each of the 11 opponents ran alone for two laps. The table gives the slowest driver's time gap to the quickest on lap two.

| Player car selected | Monza | Spa | Nürburgring GP |
|---|---:|---:|---:|
| Miata | 0.48% | 0.38% | 0.35% |
| 911 GT3 RS | 0.38% | 0.31% | 0.42% |
| P1 | 0.27% | 0.28% | 0.30% |

In [full grids](tests/field.cpp), first, sixth and eleventh all got faster at each step across nine levels on 16 courses for all 17 player cars. With starts and battles included, the median first-to-last gap on Unbeatable was 4.56%. These are simulated results. They measure consistency across the field and how the levels compare. A human driver's experience will vary.
