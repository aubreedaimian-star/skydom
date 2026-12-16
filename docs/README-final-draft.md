# Skydom — what the birds lose

**CASA0019 Data Device · Group: Data Wizards**
Namita · Tim · Aubree

A turntable whose record is a place. Flip the toggle and Skydom starts listening
to the live sky over one of two patches of east London. Put a bird token in a
seat and that bird sings — until an aircraft passes overhead and pushes it down.
It never silences the bird. You hear it lose.

| | |
|---|---|
| **Live site** | https://aubreedaimian-star.github.io/skydom/ |
| **AR twin** | https://aubreedaimian-star.github.io/skydom/ar/ |
| Queen Elizabeth Olympic Park | 51.5385, −0.0165 |
| Royal Docks | 51.5048, 0.0495 |

> The AR twin needs HTTPS — phone browsers refuse camera and geolocation access
> on anything else. GitHub Pages must be enabled for it to work at all.

## What it does

An outer ring of 65 pixels is the sky: one dot per aircraft, at its true compass
bearing, brighter as it gets louder. An inner ring of 50 is the birds: its colour
says which bird is singing, and it breathes — steady when the song is getting
through, gasping when a plane is on top of it. A magnet under the plate drags a
model plane toward the nearest aircraft. The speaker mixes birdsong against
engine noise using the same number that drives all of it.

### The acoustic model

Every aircraft contributes, scaled by distance:

```
slant range = hypot(ground distance, altitude)     # altitude is most of the story
plane dB    = 88 − 20·log10(slant / 300)           # 88 dB at 300 m, −6 per doubling
masker      = 10·log10(Σ 10^(dB/10))               # energy sum across all aircraft
clarity     = clamp((62 − masker + 6) / 12, 0, 1)  # 62 dB = a songbird at 10 m
```

`clarity` drives the ring brightness, the breath rate, the ducking depth and the
AR readout. One number, four outputs, so they can never disagree.

**What we found.** Our first design used a proximity threshold — any aircraft
inside ~6 km silenced the bird. On 13 December both sites held more than thirty
aircraft overhead and *not one* inside that radius, so the masking event never
fired once. Real London traffic is high and lateral, not low and overhead. We
replaced the threshold with the graded model above. The device told us our model
was wrong.

## Repository

```
esp32/skydom_v3/        firmware v13.5 — copy config.example.h to config.h first
esp32/skydom_magnet_test/   standalone servo + magnet rig test
ar/                     the AR twin: MindAR + A-Frame + MQTT, 3 image targets
cad/                    parametric CAD (trimesh) and every printable STL
laser/                  laser-cut PDFs for the plate, rings and CASA block
print/                  A4 sheets: the two bird discs, and the side-panel backdrop
docs/                   devlog, blueprint, wiring, block diagram, internal layout
```

### Firmware

Arduino IDE, board **ESP32 Dev Module**, **esp32 core 2.0.17 — not 3.x**
(3.x moves `analogRead()` onto the new ADC driver and clashes with the legacy
I2S driver, aborting at boot). Libraries: Adafruit NeoPixel, ESP32Servo,
DFRobotDFPlayerMini, PubSubClient, ArduinoJson v7.

Copy `config.example.h` to `config.h` and fill in Wi-Fi and MQTT.
`config.h` is gitignored — never commit it.

Open the Serial Monitor at 115200 and type `?` for the bench console. The useful
ones: `D` demo mode (one plane circling — use this to show the piece), `0 1 2`
play a bird, `R` rebuild the audio link, `C` cycle ring palettes, `b<n>` ducking
depth, `B<n>` breath depth.

### AR targets

`ar/skydom.mind` holds three image targets, in this order:

| index | target |
|---|---|
| 0 | SKYDOM sleeve |
| 1 | white disc — Queen Elizabeth Olympic Park |
| 2 | black disc — Royal Docks |

The order is baked in; `ar/index.html` refers to targets by number.
Set `EBIRD_KEY` in `ar/index.html` for sighting counts — free at
https://ebird.org/api/keygen. Everything else works without it.

## Data sources

Live aircraft from adsb.lol, adsb.fi and airplanes.live, relayed through a
Cloudflare Worker because the campus network blocks them directly. Bird records
from eBird. Birdsong from xeno-canto.
