# Garage speed references

These are the Stock limits in Kaze 3.2. Build 8 starts with a 5% higher limit. Use **B** on the keyboard or **LB / L1** on a controller in the garage to switch back to Stock. The game stores the source figure in metres per second and rounds the converted number for the HUD. Changing units never changes the physics. A slipstream adds acceleration up to the same limit. You need enough straight road and a high enough gear to reach it.

| Car or reference trim | Stock limit | Reference |
|---|---:|---|
| Porsche 911 GT3 RS, 992 | 296 km/h | [Porsche specifications](https://download.newsroom.porsche.com/dam/jcr%3A1d390f77-93c3-49c0-89c7-634f5f02b26a/S22_3515_en.pdf#page=4) |
| Mazda MX-5 Miata, 1999 1.8 | 123 mph | [Car and Driver road test](https://www.caranddriver.com/reviews/a15142268/1999-mazda-mx-5-miata-road-test-review/) |
| Lamborghini Huracán EVO | 325 km/h | [Lamborghini](https://www.lamborghini.com/history/huracan-evo) gives a lower bound of 325 km/h. The game uses that threshold. |
| Toyota GR86, manual | 140 mph | [Toyota UK](https://media.toyota.co.uk/wp-content/uploads/sites/5/pdf/220523M-GR86-Press-Kit.pdf#page=16) |
| Toyota GR Supra 3.0 | 155 mph | [Toyota UK](https://media.toyota.co.uk/wp-content/uploads/sites/5/pdf/220607M-GR-Supra-Tech-Spec.pdf) |
| Ford Mustang GT, 2022 European manual | 249 km/h | [Ford Europe](https://media.ford.com/content/dam/fordmedia/Europe/documents/en/2022/2022_Mustang_Tech_Spec_EU.pdf) |
| BMW M4 CSL | 307 km/h | [BMW Group](https://www.press.bmwgroup.com/greece/article/attachment/T0391993EL/551820) |
| Nissan GT-R R35 | 315 km/h | [Nissan GT-R brochure](https://www-europe.nissan-cdn.net/content/dam/Nissan/za/brochures/2017%20GTR%20R35.pdf#page=24) |
| Chevrolet Corvette C8 Stingray, base | 194 mph | [Chevrolet](https://media.chevrolet.com/content/dam/Media/images/US/Release_Images/2019/08-19/2020-corvette-stingray-pricing.pdf) |
| Audi R8 V10 performance quattro | 331 km/h | [Audi](https://www.audi-mediacenter.com/en/the-audi-r8-until-2024-updated-dynamics-for-the-high-performance-sports-car-11734/download#page=10) |
| Ferrari F8 Tributo | 340 km/h | [Ferrari](https://www.ferrari.com/content/dam/ferrari-fcom/old/pdf/cs_reveal_ferrari_f8_tributo_gbr.pdf#page=3) |
| McLaren 720S | 341 km/h | [McLaren](https://cars.mclaren.com/de_de/legacy/720s) |
| McLaren P1 | 217 mph | [Car and Driver](https://www.caranddriver.com/reviews/a15108986/2014-mclaren-p1-test-review/) |
| Ferrari LaFerrari | 350 km/h | [Ferrari](https://www.ferrari.com/content/dam/ferrari-fcom/old/pdf/cs_paris_motor_show_gbr.pdf) describes the matching coupé and Aperta performance as over 350 km/h. The game uses that threshold. |
| Bugatti Chiron | 420 km/h | [Bugatti](https://newsroom.bugatti.com/en/press-releases/bugatti-chiron-the-importance-of-the-chiron-in-the-automotive-world) |
| BMW M3 E92, standard limiter | 250 km/h | [BMW M E92 history](https://www.bmw-m.com/en/topics/magazine-article-pool/bmw-m3-e92-e90-and-e93.html) |
| BMW M4 F82, standard limiter | 250 km/h | [BMW launch specifications](https://www.press.bmwgroup.com/latin-america-caribbean/article/attachment/T0162387EN/243471#page=26) |

## Gearbox variants

Both [E92](https://www.bmw-m.com/en/topics/magazine-article-pool/bmw-m3-e92-e90-and-e93.html) and [F82](https://www.press.bmwgroup.com/latin-america-caribbean/article/attachment/T0162387EN/243471#page=26) offer a six-speed manual and seven-speed dual clutch. The [1999 Miata](https://drivechicago.com/reviews/article/844/you-have-to-love-it) uses a five-speed manual or four-speed automatic in the game. The [GR Supra](https://www.toyota.co.uk/content/dam/toyota/nmsc/united-kingdom/brochure/gr-supra.pdf#page=20) and [Mustang GT](https://media.ford.com/content/dam/fordmedia/North%20America/US/product/2022/mustang/2022MY-Mustang-Order-Guide.pdf#page=12) have six manual gears and eight or ten automatic gears respectively. The [M4 CSL](https://newsroom.bmwgroup.com/americas/the-bmw-m4-csl/) retains its eight-speed gearbox in all modes.

Each tune uses one speed cap per model across transmissions. Automatic, manual and clutch controls are available on every model. The cars are stylized approximations. Gear spacing, acceleration, braking, tires, downforce and engine mixing use arcade tuning. Equipment, year, market and conditions can affect real vehicles.

## Final gear timing

These are Build 11 full-throttle results from [the flat-road test](tests/gearing.cpp). The two time columns measure seconds from shifting into top gear to reaching the limiter with the faster tune. The manual test shifts at 97.5% of redline. Wind, gradients, corners, surface, damage and drafting can affect actual play.

| Model | +5% km/h | +5% mph | Automatic | Manual |
|---|---:|---:|---:|---:|
| 911 GT3 RS | 310.8 | 193.1 | 17.64 s | 17.47 s |
| MX-5 Miata | 207.8 | 129.1 | 20.33 s | 19.28 s |
| Huracan EVO | 341.2 | 212.0 | 17.52 s | 17.35 s |
| GR86 | 236.6 | 147.0 | 18.47 s | 18.28 s |
| GR Supra 3.0 | 261.9 | 162.7 | 16.87 s | 17.73 s |
| Mustang GT | 261.4 | 162.4 | 15.69 s | 17.71 s |
| M4 CSL | 322.3 | 200.3 | 17.05 s | 16.83 s |
| GT-R R35 | 330.7 | 205.5 | 18.89 s | 18.73 s |
| Corvette C8 | 327.8 | 203.7 | 16.71 s | 16.51 s |
| R8 V10 | 347.6 | 216.0 | 17.85 s | 17.67 s |
| F8 Tributo | 357.0 | 221.8 | 18.02 s | 17.87 s |
| 720S | 358.0 | 222.5 | 17.65 s | 17.52 s |
| P1 | 366.7 | 227.9 | 17.70 s | 17.58 s |
| LaFerrari | 367.5 | 228.4 | 17.02 s | 16.90 s |
| Chiron | 441.0 | 274.0 | 18.93 s | 18.74 s |
| M3 E92 | 262.5 | 163.1 | 17.96 s | 17.76 s |
| M4 F82 | 262.5 | 163.1 | 17.36 s | 17.67 s |
