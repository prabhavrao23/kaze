# Kaze 3.2 · Build 19 verification

## Unbeatable pace

The [Monza test](tests/calibration.cpp) runs one lap in a MAX 911 GT3 RS at 120 Hz with ghosting on. The scripted driver uses regular controls. Each mistake changes only the approach to the first chicane between 550 and 675 metres. With the app's compiler settings (`-O3 -ffast-math`), the leading rival finished in 1:44.827 on every run.

| Run | Time | Finish |
| --- | ---: | ---: |
| Clean | 1:44.630 | 1st |
| Missed apex | 1:44.930 | 2nd |
| Late braking | 1:45.230 | 2nd |
| Lifted off throttle | 1:45.521 | 3rd |
| Cautious throughout | 1:55.644 | 12th |

The same cautious lap won on Average. With the standard test flags (`-O3`), the leading Unbeatable rival finished in 1:44.833 and all positions were identical. Winning margins vary with the car, circuit, assists and traffic.

The [isolated lap test](tests/precision.cpp) runs 11 equal Stock cars separately at Monza, Spa and Nürburgring GP, using the Miata, GT3 RS and P1 in turn. All 99 flying laps beat their Build 9 benchmarks. Within each field, the slowest time was 0.19–0.23% behind the fastest.

## Full race grids

The [field test](tests/field.cpp) ran 2,448 races at 120 Hz across all 17 MAX cars, 16 courses and nine levels with the player slot empty. Each step in difficulty reduced the finish time of the first, sixth and last rivals on every course for every car. All 11 opponents finished every race. There were 6,310 passes, six separation corrections, zero overlap frames and zero stall frames. On Unbeatable the median gap from first to last was 4.76% in mixed fields.

Every winning time improved over Build 18. The table averages the percentage reduction in winning time across the 272 car and course combinations at each level.

| Difficulty | Time saved |
| --- | ---: |
| Tourist | 28.68% |
| New Racer | 27.31% |
| Novice | 25.24% |
| Average | 19.47% |
| Above Average | 12.32% |
| Highly Skilled | 8.17% |
| Expert | 5.04% |
| Pro | 3.29% |
| Unbeatable | 2.61% |

## Build 18 verification

### Race difficulty

- Compared the archived Build 9 race planner and Build 18 across nine levels at Monza, Spa and Nürburgring GP using identical Stock fields of Miatas, GT3 RSs and P1s. The 891 rival plans matched for grid position, start delay, top speed, acceleration, braking, line precision, attack and sum of sampled corner speed targets. Across 81 starts at 60 Hz the mean absolute difference in winning times was 0.41%, with a maximum of 1.08%.
- The [isolated lap test](tests/precision.cpp) checks 99 Stock flying laps against archived Build 9 results with 1% tolerance for shift interruptions. The [Monza test](tests/calibration.cpp) checks a faster approach against the restored Unbeatable field.
- The [full grid test](tests/field.cpp) ran all 17 MAX cars on 16 courses at nine difficulties at 120 Hz. All 2,448 fields finished with 3,791 passes, four separation corrections, no overlap or stall frames and no regressions in first, sixth or last place times. The Unbeatable median first-to-last gap was 6.73%.

## Build 11 verification

Tested locally on Apple silicon. Results describe the exercised scenarios. A physical PS5 or Xbox controller, long thermal testing and subjective lap difficulty still need player feedback.

## Build 10 graphics

**Building visibility.** At 5.78 and 5.80 seconds in the first Dec 20 recording, a distant tower changed from windows to a pale wall. The two surfaces were 3.5 cm apart. The old depth projection returned the same value for 1,440 of 5,040 pairs in the precision check. With reversed floating-point depth, all 5,040 pairs were distinct. The new building mesh also uses a single exterior per face. The orthographic shadow and reflection passes keep their original depth convention.

**Metal readback.** In an isolated test, two contrasting surfaces were spaced 3.5 cm apart at distances from 205 to 557 m. The test alternated submission order over 72 headings. All 3,528 sampled pixels showed the nearer surface. The city drive also completed 480 consecutive Metal frames with a nonuniform scan line in each, four complete camera rotations and all four graphics presets. This covers the observed wall interference. VSync Off can still introduce display tearing.

**Driving preview.** The [12-second clip](previews/Bay-City-Build-10.mp4) uses game-rendered 1080p frames and the game's stereo mix, encoded offline at 60 fps. The F8 follows a scripted throttle and stick sequence with Auto-Steering and 11 positioned traffic vehicles. The [comparison](previews/Bay-City.html) holds the camera and vehicle positions constant between the previous scenery and Build 10. The older views were captured after the projection fix, before replacing the scenery.

**Continuous drive.** Running the same inputs at 2560 × 1440 Ultra offscreen took a median of 12.35 ms of GPU time, with a 95th percentile of 14.13 ms and a maximum of 15.68 ms. All 720 measured frames met the 16.67 ms target for GPU work. Three buffers were in flight. Neither the encoded video nor these GPU durations measure display FPS.

**Route stress test.** This separate test rapidly visits positions around each complete route, alternates cockpit and chase views, uses Heavy traffic or all 11 opponents, and waits for Metal completion each frame. Times include CPU submission and GPU work, excluding presentation. Runs on the M4 MacBook Air at 2560 × 1440 were paced at 60 Hz. High completed 3,293 of 3,600 frames within 16.67 ms and Ultra completed 3,285. This was a small difference in separate runs. It does not establish a performance advantage in every scene.

| Route | High median | High p95 | Ultra median | Ultra p95 | Ultra over 16.67 ms out of 600 |
|---|---:|---:|---:|---:|---:|
| Surf Coast | 10.97 ms | 17.22 ms | 12.76 ms | 17.34 ms | 55 |
| Red Dust | 11.23 ms | 17.05 ms | 10.55 ms | 18.17 ms | 53 |
| Bay City | 12.61 ms | 18.32 ms | 12.62 ms | 19.18 ms | 77 |
| Nordschleife | 13.29 ms | 18.63 ms | 13.49 ms | 17.48 ms | 56 |
| Spa-Francorchamps | 12.26 ms | 17.39 ms | 12.98 ms | 16.89 ms | 35 |
| Monza | 12.72 ms | 16.57 ms | 13.62 ms | 16.85 ms | 39 |

**Window checks.** Both cycles of High, Balanced, Low and Ultra ran at a 2734 × 1538 drawable size. VSync switched on, off and back on. The muted Ultra smoke test completed 957 driving frames with both cameras and Heavy traffic across six routes. macOS marked 929 frames as occluded. A second run requiring a visible window timed out waiting for visibility. A sustained visible 60 FPS has not been verified.

**Regression tests.** The full 98-view set rendered successfully, including circuit pits, grandstands, cockpit, tunnels, ghosting, smoke and all 17 vehicle inspections. The CPU, virtual controller, handling, engine mix, gearing, race and field suites passed. The ZIP was extracted, compared with the signed app and checked with macOS code signing tools.

## Build 9 VSync

The graphics check started with sync on and again with a launch-time preference override of off. It changed graphics presets in the garage and on the road, then used the pause setting to switch sync during a drive. The test read the Metal layer’s sync flag, verified the draw mode, and confirmed presentation requests continued in each phase. The controller test covered the garage and all three pause menus.

On a visible 100 Hz display at 2214 × 1246 window pixels with Low graphics, a 110-frame sample measured 99.1 renders/s on, 422.1 off and 99.2 back on. The second run gave 98.7, 398.0 and 98.8. With sync off, the app requested 26 and 27 presentations in the respective 110-frame samples. The counter measures render submissions. These figures are short samples, and the display cannot show 400 distinct frames in a second.

## Build 11 race pace

The table gives the winning AI time in seconds for one lap with the 911 GT3 RS and +5% tune selected. The 11 opponents drive together from a staggered grid. The player slot stays empty so the player cannot affect these results. [All 2,448 grids](previews/Build-11-Race-Times.csv) include times for each finishing position. [Race analysis](RACING.md) covers reference speeds, individual opponents and the player tests.

| Course | Tourist | New Racer | Novice | Average | Above Average | Highly Skilled | Expert | Pro | Unbeatable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| South Freeway | 196.8 | 176.7 | 160.2 | 147.3 | 138.5 | 132.9 | 129.5 | 128.3 | 126.7 |
| Gumtree Pass | 207.6 | 186.9 | 169.6 | 156.9 | 147.2 | 139.9 | 135.2 | 133.5 | 131.2 |
| Bay City | 110.2 | 98.7 | 89.3 | 82.8 | 78.1 | 74.6 | 72.4 | 71.6 | 70.6 |
| Surf Coast | 272.1 | 244.2 | 221.2 | 203.6 | 191.6 | 184.0 | 179.5 | 177.9 | 175.9 |
| Red Dust | 242.6 | 220.4 | 201.6 | 187.8 | 177.9 | 170.9 | 166.5 | 165.0 | 163.1 |
| Sunset Downs | 226.4 | 203.3 | 184.3 | 169.0 | 158.3 | 151.5 | 147.3 | 145.9 | 143.8 |
| Albert Park | 190.4 | 168.2 | 149.4 | 135.5 | 126.2 | 119.7 | 115.6 | 114.3 | 112.5 |
| Spa-Francorchamps | 235.0 | 207.8 | 185.3 | 168.9 | 156.9 | 148.5 | 143.6 | 141.8 | 139.4 |
| Monza | 172.8 | 154.8 | 140.5 | 130.6 | 123.1 | 117.5 | 114.4 | 113.1 | 111.0 |
| Silverstone | 214.0 | 188.9 | 168.1 | 153.3 | 142.5 | 134.7 | 130.1 | 128.4 | 126.4 |
| Imola | 176.9 | 157.1 | 140.8 | 128.9 | 120.2 | 114.2 | 110.3 | 109.0 | 108.3 |
| Interlagos | 167.1 | 146.5 | 129.3 | 116.9 | 107.6 | 101.0 | 97.3 | 96.8 | 94.9 |
| Hungaroring | 181.9 | 160.6 | 143.0 | 130.3 | 121.2 | 114.7 | 110.8 | 109.4 | 107.6 |
| Zandvoort | 173.3 | 152.8 | 135.7 | 123.6 | 114.7 | 108.3 | 104.4 | 103.0 | 101.7 |
| Nurburgring GP | 203.9 | 180.2 | 160.6 | 146.6 | 136.2 | 128.8 | 124.3 | 123.4 | 120.9 |
| Nordschleife | 697.2 | 610.1 | 534.7 | 482.1 | 444.5 | 417.2 | 400.2 | 393.6 | 386.1 |

## Handling and field tests

- **2,448 fields at 120 Hz** covered 17 player cars, 16 courses and all nine levels using the app’s compiler options. All fields finished. First, sixth and eleventh finishers improved at every difficulty step. The simulation counted 8,958 completed AI passes, 1,100 on Unbeatable, with zero last-resort spacing corrections, stalls or overlap frames. The overlap check uses 4.55 m longitudinally and 1.94 m laterally in route coordinates. Angled scrapes and contact caused by a player remain possible. A separate 60 Hz run covered 272 Unbeatable starts. Two moving-pass tests checked clearance alongside the player.
- **Shared handling** matched speed, gear, position, heading and slip for 600 input steps per car across all three modes on the same empty stretch. The reference tests also passed with AddressSanitizer and UndefinedBehaviorSanitizer. A separate sweep completed 272 Auto-Steering and Assisted braking laps, one per car and course with automatic shifting, without a barrier hit.
- **96 driving runs** covered three player vehicles across 16 routes in races and time trials, including three-lap Nürburgring GP races. Auto-Steering with Assisted braking also completed every route on its own without a barrier hit.
- **6,260 crossing checks** covered both sides of all 626 flag pairs across 16 routes, including finishes. These tested the centre, the pole, 2 cm inside and outside the car’s edge at the pole, and the runoff. Separate driving tests covered late rejoining, reversing, shortcuts and recovery. All 32 off-centre scenarios avoided full stops. Narrow clips retained over 54 m/s from a 67 m/s approach. Direct traffic and rival impacts, clean passes, wall glances, hard stops, all damage choices, timed ghost release, rewind and the seven tunnels passed.
- **Input and audio** covered shifts and over-rev rejection, clutch hold, stick orbit through 360°, upward flicks, return to the driving camera, map panning, FPS and tune controls, the keyboard and a simulated extended gamepad. Tested all 34 audio layers. The final E92 mixer test measured 4.0 dB more signal power in the tunnel at constant RPM and throttle.
- **Graphics and startup** rendered 98 Metal scenes, including the front and rear inspection views for all 17 cars, cockpit, chase, ghosting, drift and burnout. The previous live preset test changed quality twice through High, Balanced, Low and Ultra in the garage and while driving. The drawable remained at 2214 × 1246 through both cycles.
- **Windowed driving in build 8** timed out twice waiting for visibility. A retry with `--smoke --allow-occluded` checked GPU completion for 1,787 driving frames on all six routes in both cameras. The audio engine ran muted. macOS reported all frames occluded, so this test cannot verify visible presentation.

## Steering and gear timing

The virtual gamepad test used 54% left-stick travel for 100 ms. On Standard steering the 911 GT3 RS turned 2.34° at 18 m/s, 1.28° at 35 m/s and 0.90° at 54 m/s. At 35 m/s under full braking the result was 1.02°. Each car passed the speed and braking comparisons.

All 68 full-throttle tests reached the specified limit in the correct final gear. The test repeats a level stretch, with automatic and clutch-operated shifts, in both tunes. The [timing table](SPEEDS.md#final-gear-timing) shows seconds in final gear for each model.

| Time from launch | 100 km/h | 200 km/h | 300 km/h | 400 km/h |
|---|---:|---:|---:|---:|
| Timer in the supplied 7.41 pm recording | 2.78 s | 6.12 s | 12.45 s | 28.93 s |
| Chiron, automatic, Stock | 2.67 s | 6.10 s | 12.83 s | 28.47 s |
| Chiron, automatic, +5% | 2.55 s | 5.82 s | 11.88 s | 24.36 s |

The reference car shows six forward gears. The Chiron has seven in Kaze. This comparison checks how acceleration tapers. The timing figures describe the game.

## 1440p frame timing in build 8

A paced run on High with heavy traffic or a full race field completed **3,594 of 3,600 frames** within 16.67 ms (99.8%). Timing includes CPU and GPU work offscreen. It excludes display presentation.

| Route | Median | 95th percentile | Over 16.67 ms out of 600 |
|---|---:|---:|---:|
| Surf Coast | 8.75 ms | 12.70 ms | 0 |
| Red Dust | 7.68 ms | 12.13 ms | 1 |
| Bay City | 7.82 ms | 12.47 ms | 1 |
| Nordschleife | 10.54 ms | 12.83 ms | 1 |
| Spa-Francorchamps | 11.07 ms | 13.37 ms | 0 |
| Monza | 11.14 ms | 15.14 ms | 3 |

See [Build and verify](README.md#build-and-verify) to repeat these tests.
