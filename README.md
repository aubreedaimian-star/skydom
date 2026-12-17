# Skydom: who shares the Park's sky?

**CASA0019 Sensor Data Visualisation · Theme: Vis @ QEOP · Strand: Biodiversity (soundscapes)**

| | |
| --- | --- |
| Group | DATA WIZARDS |
| Members | Namita Senthil Kumaran, Tim Gantumur, Aubree Daimian  |
| Repository | https://github.com/aubreedaimian-star/skydom|
| Leaflet (GitHub Pages) | https://aubreedaimian-star.github.io/skydom/ |
| Showcase | Thursday 17 December 2026 |


---

## 1. What Skydom is

Skydom is a desk instrument shaped like a vinyl turntable. It listens to the sky over Queen Elizabeth Olympic Park and converts it into one number a person can picture without being told how:

![Skydom, built and lit](images/finalcover.png)


## The device

<table>
<tr>
<td width="50%"><img src="images/bird1.png" alt="A bird token in its seat and the inner ring lit"></td>
<td width="50%"><img src="images/upview.png" alt="Both rings seen from directly above"></td>
</tr>
<tr>
<td><b>A bird in its seat.</b> The inner ring takes that bird's colour and breathes with it — steady when the song is getting through, gasping when a plane is on top of it.</td>
<td><b>At rest.</b> No bird seated and no aircraft in range.</td>
</tr>
</table>

![Plan view of the top plate: compass rose, both rings, the three bird seats and the tonearm](images/skydomtopview1.png)

North is printed on the plate. The outer ring puts each aircraft at its true
compass bearing against it, so a dot on the table points at a real aeroplane in
the sky above you.

![All three bird tokens and the model aircraft on the plate](images/perspective1.png)

![Hand-drawn final concept: turntable with plane compass band, light-intensity ring, grooves and tonearm, QEOP / Royal Docks switch](docs/img/02-concept-final.png)
*Figure 2 — Final concept, drawn by Namita, 3 Dec. The switch picks the site, the ring is an aircraft compass (N, S, E, W), the frosted ring glows with closeness, the grooves are the turntable.*

![Hand sketches from 3 Dec: compass ring, light on when a plane moves, the QEOP site with sensor spots, and the switch logic](docs/img/03-sketches-3dec.png)
*Figure 3 — Working sketches, 3 Dec. Light on while a plane moves, off when it resets; Royal Docks busy, so birdsong is affected; QEOP quiet, so birds survive.*

![Sketch of the switch logic and the turntable layout beside a QEOP panel](docs/img/03b-sketch-layout-3dec.png)
*Figure 3b — Switch logic and early turntable layout, 3 Dec.*

> **How far away could you still hear a robin?**

Birds sing to be heard. A robin's song is a message — *this patch is mine* — and the message only works if another bird can hear it. So the useful range of birdsong is not fixed. It depends on how noisy the place is. In a quiet park at dawn a robin carries thirty metres. Beside a busy road the same bird, singing just as loudly, carries two. The bird hasn't changed; the sky around it has.

### The four things that move

| Part | Shows | Driven by |
| --- | --- | --- |
| **Needle** (servo) | Audible distance, 0–40 m | Measured sound level |
| **Light ring** (24–30 WS2812B around the platter) | Aircraft compass — north at top, brightness by closeness | Live ADS-B positions |
| **Tonearm** (potentiometer at the pivot) | Time of day — outer edge 05:00, inner groove midnight | Scrubs the logged dataset |
| **Switch** (SPDT toggle) | Which sky: QEOP or Royal Docks | Changes every other output at once |

The turntable form is not decoration. A record player is an instrument that turns something invisible — a groove — into sound you can hear. Skydom does the same with the sky. And crucially, **the physical interaction is the data navigation**: moving the tonearm does not trigger the visualisation, it *is* the x-axis.

TODO add the design render and a photograph of the finished device.

---

## 2. The calculation

Everything on the device derives from one equation:

```
d = 10 ^ ((BIRD_SRC_DB − ambient_dB) / 20)
```

where `BIRD_SRC_DB = 75 dB` at 1 m — a **stated assumption** taken from published songbird source levels, not something we measured. Sound attenuates by 6 dB per doubling of distance, so:

| Ambient | Audible distance |
| --- | --- |
| 45 dB | 31.6 m |
| 60 dB | 5.6 m |
| 70 dB | 1.8 m |

This is the part that matters for the mark. Showing three datasets side by side is integration. Computing a **new value out of two of them**, and putting that value on the dial, is doing something with the data. Nobody has to be told what thirty metres means.

---

## 3. Context, rationale, and the finding that reversed

**The Park was built to hold wildlife.** 525 bird boxes, 150 bat boxes, a Biodiversity Action Plan 2025–2030, and records including kingfisher, black redstart, Cetti's warbler and peregrine. Most visitors hear none of it. Background in `docs/birdsong-planes-and-sky.md`.

**The original claim** was that aircraft steal the Park's quiet, and the device would show birdsong vanishing under a plane.

**The evidence points the other way.** London City Airport logged 50,992 flights in 2025 — around 140 a day — but Stratford sits off the tightest departure lines and the aircraft above the Park are high. If the Park is genuinely quiet, nothing dramatic happens there, and a demo built on drama fails.

So the claim is the reverse, and it is a better one:

> **The Olympic Park is a refuge. Five kilometres east, it isn't.**

Nobody sets out to find that. It is unexpected, it is defensible, and it turns the switch from a bonus feature into the entire argument.

### The LCY weekend curfew: a free controlled experiment

London City Airport has had a **24-hour weekend curfew since its 1986 planning permission** — no operations between 1pm Saturday and 12:30pm Sunday. Log the same spot across a weekend and aircraft movements drop to zero for 23 hours. If the sound level drops with them, aircraft matter at that site. If it doesn't, they don't — and that is still a finding.

TODO: state the measured result here. This is the single most important empty space in this document.

---

## 4. The two sites

| | QEOP | Royal Docks |
| --- | --- | --- |
| Coordinates | 51.5385, −0.0165 | 51.5048, 0.0495 |
| Relationship to LCY | ~5 km north-west, off the tightest departure lines | Directly under the approach |
| Sound level | **Measured** with our microphone | TODO — modelled until measured |
| Role in the argument | The refuge | The comparison |

The Royal Docks figure is currently projected (`penalty = 18.0 * closeness`) and the firmware **blinks the bar whenever the displayed number is modelled rather than measured**. That honesty is deliberate: the brief penalises missing and wrong references, and the device should not pretend. One afternoon in the Royal Docks with the same microphone removes the caveat entirely.

> **Rejected on provenance grounds:** using other London data and presenting it as the Park's. The whole concept rests on it being *this* sky.

---

## 5. Data sources

| Source | What it gives | Measured or modelled | Where |
| --- | --- | --- | --- |
| Our microphone (INMP441) | Sound level in dB SPL | Measured, by us | Stated exactly per reading |
| UCL CE weather station | Temperature, wind speed and direction, rain, light, cloud base | Measured, live | One Pool Street roof garden, UCL East — **inside the Park** |
| airplanes.live | Aircraft position, altitude, heading, callsign | Measured, live ADS-B | Any point and radius, no API key |

The weather station matters more than it looks. It is a Davis Vantage Pro 2 physically *in* the Park, so the project is not borrowing a London-wide forecast and calling it the Park's — it reads the Park's own air. Wind direction also does real work: it decides whether aircraft noise is carried toward a listener or away.

- MQTT topic `UCL/OPS/Garden/WST/dvp2/loop` on `mqtt.cetools.org`, WebSocket port 8080/8081
- `GET https://api.airplanes.live/v2/point/{lat}/{lon}/{radius_nm}` — ~1 req/s, non-commercial. Backups: adsb.fi, adsb.one

Both sites are covered by **one** API call — a single centre and radius containing both — to stay inside the rate limit.

**Rejected:** OpenWeatherMap (One Call 3.0 needs a payment card; modelled London-wide data is worse than an in-Park sensor) and iNaturalist as a live feed (historical human observations; kept as a reference layer in the twin).

---

## 6. System overview

```
 INMP441 mic (on the device) ──────────────────┐
                                               │  dB SPL published back
 airplanes.live (both sites, one call) ──┐     │  on <prefix>/cmd/ambient
 UCL CE weather station (MQTT) ──────────┼──> skydom_poller.py
                                         │          │
                                         │          v
            class MQTT broker:  <prefix>/state  (JSON, retained, both sites)
                                   │                    ^
                                   v                    │ <prefix>/cmd/#
                   ESP32: ring + needle + speaker  <──── switch, tonearm
                                   │
                   Babylon.js twin (same <prefix>/state) → AR twin: A-Frame + MindAR (same <prefix>/state)
```
![Block diagram: microphone and APIs into the poller, one MQTT state topic out to the ESP32 device and the Babylon twin](docs/img/04-block-diagram.png)
*Figure 4 — System block diagram. Device and twin subscribe to the same topic, so they cannot disagree.*

One ESP32 runs the device. One laptop or Pi gathers the data. The device never calls an API itself — the physical and the digital read the same message, so they cannot disagree. That shared stream is what the mark scheme means by "seamlessly integrated", and it is scored in **both** device rows.

---

## 7. Technologies

| Layer | What we used | Why |
| --- | --- | --- |
| Sound sensing | INMP441 I2S MEMS microphone | Datasheet sensitivity −26 dBFS @ 94 dB SPL gives `dB SPL = dBFS + 120`, ±3 dB — citable decibels, not arbitrary units |
| Data glue | Python 3 (`requests`, `paho-mqtt`), `pi/skydom_poller.py` | One small program, testable offline |
| Messaging | MQTT (course broker) | Course standard; twin and device share one topic |
| Device | ESP32 (Arduino framework), PubSubClient, ArduinoJson, Adafruit NeoPixel, Servo | WiFi built in; I2S for the microphone; enough ADC1 pins |
| Output | WS2812B ring, MG90S servo, DFPlayer Mini + speaker | |
| Fabrication | TODO printer, filament, slicer, settings; frosted acrylic cut at Pool Street | |
| Twin | A-Frame 1.5 + MindAR 1.2.5 image tracking, in the phone browser; live ADS-B from adsb.lol through a Cloudflare Worker relay; weather panel from Open-Meteo (modelled) | Runs from a link, no app install; the sticker is the anchor |
| Design | Claude Design canvas, 3 boards | |
| Design | Hand sketches and Procreate drawings (Figures 2–3); digital boards for the print stack (Figure 6) | TODO CAD tool for the print |

**Why ESP32 and not ESP8266:** the 8266 has one analog pin and no usable I2S here. Note also that ESP32 **ADC2 stops working when WiFi is on**, so the tonearm potentiometer is on GPIO 34 (ADC1, input-only).

---

## 8. Physical device

![Wiring diagram: ESP32 with INMP441 on I2S, WS2812B ring, MG90S servo, potentiometer and SPDT switch](docs/img/05-wiring.png)
*Figure 5 — Wiring. LEDs and servo are powered from the 5V supply directly, not through the ESP32.*

![Exploded section through the light window showing the five print layers and the 10–12 mm air gap](docs/img/06-print-stack.png)
*Figure 6 — Print stack. The air gap is the only true dimension; the rest is exploded for clarity.*


### Controls and behaviour

- **Light ring:** LED 0 points north. Brightness scales with closeness. Two aircraft means two lights — the reason it is a ring and not a pointer.
- **Needle:** servo, smoothed, `detach()` once settled so it stops buzzing next to the speaker.
- **Tonearm:** 10k linear potentiometer; the shaft *is* the pivot.
- **Switch:** SPDT, publishes the chosen site back to `<prefix>/cmd/`.
- **Offline behaviour:** if the broker goes quiet the device falls back to replay. The microphone keeps working regardless, because it needs no network.

### The print stack

Five layers, and one dimension matters more than the rest:

| Layer | Spec |
| --- | --- |
| 1. Top plate | White PLA, 2 mm. Window cut as a **ring**, not a hole |
| 2. Diffuser ring | The only translucent part. Flush in a 1 mm rebate |
| 3. **Air gap** | **10–12 mm.** Too small and you see individual LEDs; too large and the light smears |
| 4. LED ring | 24–30 WS2812B facing up, inset 2 mm inside the window |
| 5. Base | ESP32, servo, DFPlayer, speaker. Cable exit at the back |

**Diffuser options,** cheapest first: baking parchment between clear layers (free, tonight's gap test); frosted acrylic 2 mm laser-cut with the groove lines **engraved** so they glow (best result, free at Pool Street, book early); printed white PLA 0.8 mm, two walls, 0% infill, **printed flat** so layer lines run across the light.

What does not work is printing grooves as raised ridges in opaque PLA. Engraved lines in a translucent sheet are the trick.

### Electrical notes that will bite if skipped

1. **One common ground** between the 5V supply and the ESP32.
2. **1000 µF capacitor** across the LED ring's power, physically close to it.
3. **1N4001 in series with the strip's +5V** — drops the supply to ~4.3V, which drops the logic threshold, so 3.3V data from the ESP32 is read reliably.
4. **470Ω on the data line**; **1k in series with DFPlayer RX**.
5. LEDs and servo powered from the 5V supply **directly**, never through the ESP32's 5V pin.

TODO: print files (STL), print settings, diffuser test photographs, assembly photographs.

---

## 9. Digital twin

**Live AR:** [aubreedaimian-star.github.io/skydom/ar](https://aubreedaimian-star.github.io/skydom/ar/) · code in [`ar/`](ar/). Point a phone at the Skydom sticker (`ar/skydom-sticker-print-90mm.png`, N badge facing north) to see the QEOP model with live aircraft over it.

![AR view: the QEOP building model on the Skydom sticker, live aircraft with trails, landmark labels](docs/img/07-ar-feature.png)
*Figure 7 — AR twin, live (15 aircraft). Buildings ×10 height. Aircraft height and distance compressed as stated below.*

![The Skydom sticker used as the image target, N badge top right](docs/img/08-ar-sticker.png)
*Figure 8 — Image target. Printed matte, 90 mm, placed with the N badge pointing north so aircraft directions match the real sky.*


Known constraints to document:
- `AICADGIS_mesh_model.gltf` is in **EPSG:3857 Web Mercator metres**, verified to the centimetre against the Park boundary geojson. Conversion: `x = R·(lon·π/180)`, `y = R·ln(tan(π/4 + (lat·π/180)/2))`, R = 6378137.
- **Altitude must be compressed and the factor declared.** Aircraft fly at 600–2,000 m; the tallest thing in the Park is ~40 m. At true scale the planes are off the top of the screen.
- Drive the **visual by elevation angle, intensity by slant range**. At 900 m altitude, moving 500 m horizontally changes slant range only 900→1030 m (~3 dB) but elevation angle 90°→61°.
- `ExtrudeModelQEOP.gltf`: **≈35 m per model unit**, calibrated on two footprints (London Stadium and Westfield; 33 m N–S, 37 m E–W). Landmark labels land on their buildings within 7 m.
- **Declared compression.** Building heights ×10. Aircraft height: `y = 6 + 45·(1 − e^(−h/2500 m))` model units. Horizontal distance is true inside 2.1 km, then `r' = 60 + 70·(1 − e^(−(r−60)/250))` units, so aircraft up to 37 km (20 nm) stay on screen.
- **Browser data path.** Flight APIs block requests from web pages (CORS; airplanes.live returns 403). The AR reads adsb.lol through a Cloudflare Worker relay (`ar/proxy-worker.js`) that only forwards flight-data hosts. Figure 10.

---

## 10. How to reproduce it

```bash
# Poller
cd pi
python3 -m venv .venv && . .venv/bin/activate
pip install -r requirements.txt
cp skydom.env.example skydom.env     # broker details and microphone location
python3 test_skydom.py               # offline tests, no network needed
python3 skydom_poller.py --dry       # prints state; drop --dry to publish
python3 skydom_poller.py --log       # writes skydom_log.csv for the survey
```

**Device.** Wire as in `docs/build-guide.md`, install PubSubClient, ArduinoJson v7, Adafruit NeoPixel and Servo, copy `config.example.h` to `config.h`, upload to an ESP32 Dev Module.

**Build order — one component at a time, each tested alone before the next:** microphone → servo → mic driving servo (*this is the demo*) → LED ring → switch and tonearm → audio → print and assemble. Never print a case around electronics you haven't seen working.

**Leaflet.** `index.html` is the Data Device leaflet, built on the course CodePen template. Add real photos and the video to `img/`, fix every `TODO`, enable GitHub Pages on the main branch.

**Secrets.** `pi/skydom.env` and `esp32/skydom/config.h` are git-ignored. Check `git status` before every push — the brief explicitly penalises published passwords and API secrets.

---

## 11. Evaluation: what worked, what didn't, what next


### Design decisions we reversed

![Early dome prototype with three separate dials, 20 November](docs/img/01-initial-prototype.jpg)
*Figure 1 — The first concept: a dome with three dials. Replaced because three readings side by side is a dashboard, not an instrument.*

The most useful thing in this project is the list of things we got wrong.

| Decision | Reversed to | Why |
| --- | --- | --- |
| Dome with three separate dials | Turntable with one derived value | Three readings side by side is a dashboard. One computed number is an instrument |
| BirdNET-Go species identification | Plain sound-level microphone | Scope, and a level is what the audibility formula actually needs |
| Single needle as plane compass | LED ring for planes, servo for the needle | A needle can only point at one aircraft; the sky has several |
| London-wide modelled weather | UCL CE station on the Park | A London-wide model is not the Park's air |
| MAX9814 microphone | INMP441 | The MAX9814's automatic gain control turns gain down as sound rises — a shout and a clap read nearly the same. It would have flattened the exact difference the device exists to show |
| "Aircraft mask birdsong at QEOP" | "QEOP is a refuge; the Royal Docks isn't" | Stratford is off the departure lines |
| Historical layers (dinosaur era, colonial-era buildings) | Dropped | QEOP sits on London Clay under Devensian gravels, chalk beneath. No dinosaur-bearing strata |
| Babylon.js twin on a screen | Phone AR anchored to a sticker | The device has a physical object to anchor to; no app install |
| Flight data fetched straight from the browser | Through our own Cloudflare Worker relay | All four flight APIs block web pages (Figure 10) |
| Flat solid-colour city model | Shaded walls, ×10 heights, 50% black base | Median building is ~6 m; at sticker scale the 3D was invisible (Figure 9) |

![First AR test: blue base, flat buildings, demo flights](docs/img/09-ar-first-test.png)
*Figure 9 — First phone test, 8 Dec, 05:32. Buildings read as flat; flights were demo only.*

![Browser console: every flight API blocked by CORS](docs/img/10-ar-cors-blocked.jpg)
*Figure 10 — Why the relay exists: adsb.lol, airplanes.live, adsb.fi and OpenSky all refuse browser requests.*


### The weakness a marker will find first

On 17 December the device will be indoors, in a warm room full of people talking. The microphone will be measuring **that room**, not the Olympic Park.

The answer is to make it the demo: **the visitor is the noise.** Someone leans in and talks, and the needle drops from thirty metres to four. They stop, and it climbs back. In ten seconds a person has felt what traffic does to a robin's territory, using their own voice as the traffic. The logged Park data carries the finding; the live microphone carries the understanding.

### Known limits

- `BIRD_SRC_DB = 75` is an assumption, not a measurement.
- INMP441 sensitivity tolerance is ±3 dB. Readings are absolute but not laboratory-grade.
- The Royal Docks figure is modelled unless and until it is measured on site.
- The audibility model treats the sky as free-field. Real propagation involves ground effects, buildings and wind.

### TODO — fill from real results

- **Plane survey.** Aircraft within 3 km per day (`pi/survey_summary.py`). Altitudes. How often two overlap. Did the curfew show?
- **Sound.** Measured dB range at QEOP; at the Royal Docks; the difference in audible metres.
- **Diffuser.** Did the print scatter the light, or could you see the LEDs?
- **Feeds.** Which feed failed, when, and what the device did.
- **Showcase.** Record every question asked on 17 December.

### Future work

Time since sunrise as a fourth input; wind as a masking term on the microphone; weeks of data to test whether detections change after a plane passes; a permanent second microphone inside the Park; a third comparison site.

---

## 12. Contributions

TODO — one short paragraph per member, specific and honest. The individual reflection is marked against this.

| Member | Role | Contribution |
| --- | --- | --- |
| Namita | AR feature, 3D print / laser-cut model, sensor ordering, integration | TODO expand |
| Tim | TODO | TODO |
| Aubree | TODO | TODO |

---

## 13. References and credits

**Data and software**
- airplanes.live — https://airplanes.live (non-commercial, ~1 req/s)
- UCL Connected Environments weather station, `mqtt.cetools.org`
- InvenSense/TDK INMP441 datasheet DS-INMP441-00 — the −26 dBFS @ 94 dB SPL figure. **Cite the datasheet, not a blog.**
- Libraries: PubSubClient, ArduinoJson, Adafruit NeoPixel, Servo, paho-mqtt, requests, A-Frame, MindAR, mqtt.js
- Open-Meteo — https://open-meteo.com, weather data under CC BY 4.0; used by the AR weather panel
- adsb.lol — https://adsb.lol, data under the Open Database License (ODbL) 1.0; used live by the AR

**Aircraft noise and birdsong** (notes in `docs/birdsong-planes-and-sky.md`)
- Slabbekoorn, H. & Peet, M. (2003). Birds sing at a higher pitch in urban noise. *Nature*.
- Berlin Tegel airport closure follow-up (PMC9470256); noise masking and male–female communication (PMC3167545); Wolfenden et al. (2019) on chiffchaffs at airports; wood thrush song near an airport (2021), *Scientific Reports*.
- TODO verify every citation against the original paper and add year, journal and DOI. These were compiled from search results and not every paper was opened in full.

**Aviation**
- TODO — CAA statistics page for the 2025 LCY movement totals; the airport's planning conditions for the weekend curfew; flightpathnoise.com for the departure-line claim. **A reviewer will check the curfew claim first.**

**QEOP**
- Biodiversity Action Plan 2025–2030. TODO add links.
- Park boundary geojson; `AICADGIS_mesh_model.gltf` (supplied by TODO).

**Birdsong recordings.** TODO credit each recording individually. xeno-canto material is Creative Commons with an attribution requirement. Field recordings made by the group have no such problem and are better evidence.

**Design references.** TODO list each mood-board image with its original creator and link. Do not publish an image whose source you cannot credit.

**Generative AI.** We used Claude (Anthropic) to check and correct parts of this README and repository, and to help plan the concept, draft the poller and firmware, research data sources and compile background notes. The poller logic was tested offline (`pi/test_skydom.py`). TODO state plainly what the group tested on real hardware, what it changed, and what it verified against primary sources. The module permits GenAI use; be specific about what was generated.

---

## 14. Licence

TODO choose a licence (MIT for the code) and add a `LICENSE` file.
