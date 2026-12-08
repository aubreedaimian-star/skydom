# Skydom — devlog

**CASA0019 Sensor Data Visualisation · Vis @ QEOP**
Group: Namita, Tim, Aubree


---

## What Skydom is

A desk instrument that listens to the sky over Queen Elizabeth Olympic Park and converts it into one number a person can picture: **how far away you could still hear a robin.**

```
d = 10 ^ ((BIRD_SRC_DB − ambient_dB) / 20)
```

with `BIRD_SRC_DB = 75` dB at 1 m (a stated assumption, not a measurement).

| Ambient | Audible distance |
| --- | --- |
| 45 dB | 31.6 m |
| 60 dB | 5.6 m |
| 70 dB | 1.8 m |

A toggle flips the whole instrument between QEOP and the Royal Docks, five kilometres east and under London City Airport's approach. The form is a vinyl turntable: the tonearm scrubs through the hours of the day, an LED ring around the platter acts as an aircraft compass, and a servo needle shows the audible distance.

---

## Timeline

### 21 Nov — architecture, first scaffold
Hardware, wiring, MQTT and API research. First system flowchart including control flow. Decided on MQTT as the spine: a poller publishes state, the device subscribes.

**The plane survey was proposed on this date.** It still has not been run. Everything below was built on an unverified assumption.

### 22 Nov — repo skeleton
| File | Lines | What it is |
| --- | --- | --- |
| `README.md` | 158 | Written to the brief's own headings, 27 `TODO` markers for what only the group can supply |
| `index.html` | 121 | Leaflet, built on the course CodePen template, plus a phone layout |
| `pi/skydom_poller.py` | 529 | First poller |
| `esp32/skydom/skydom.ino` | 361 | First firmware |
| `pi/test_skydom.py` | 150 | Unit tests — geometry, audibility, parsing |
| `docs/build_pdf.sh` | 43 | pandoc + headless Chrome → the README PDF with a cover page. Warns if TODOs remain |
| `docs/birdsong-planes-and-sky.md` | 76 | The background research |

`.gitignore` set up so `pi/skydom.env` and `esp32/skydom/config.h` never reach GitHub — the brief explicitly penalises published secrets. `.example` versions ship instead.

### 24 Nov — data sources settled
`docs/build-guide.md` (202 lines) rewritten around the CE weather station.

| Source | Verdict | Why |
| --- | --- | --- |
| **UCL CE weather station** | **Use it** | Davis Vantage Pro 2 on the One Pool Street roof garden — physically inside the Park. Topic `UCL/OPS/Garden/WST/dvp2/loop` on `mqtt.cetools.org` |
| **airplanes.live** | **Use it** | `GET /v2/point/{lat}/{lon}/{radius_nm}`, no key, ~1 req/s, non-commercial. Backups: adsb.fi, adsb.one |
| OpenWeatherMap | Skip | One Call 3.0 needs a payment card, and modelled London-wide data is worse than a sensor in the Park |
| iNaturalist | Not as a live feed | Historical human observations. Keep as a reference layer in the twin |

**Rejected on provenance grounds:** using other London data and presenting it as the Park's. The brief penalises missing and wrong references, and the whole concept rests on it being *this* sky.

### 1 Dec — bench rig
`skydom_bench.ino` (243 lines) + `BENCH.md` (144 lines). Compiles clean for both ESP8266 and ESP32 behind `#ifdef`. ArduinoJson filters to survive the memory limit, `mq.setBufferSize()` because PubSubClient's 256-byte default silently drops large JSON.

**BirdNET-Go cut**, per the plan's own checkpoint. Replaced by a plain microphone measuring sound level — which turned out to be the better call anyway, because a level is what the audibility formula needs.

### 3 Dec — the comparison device, and the premise breaking
`skydom-v2/`: poller rewritten to 328 lines, firmware to 284.

- Both sites covered by **one** API call (a single centre and radius containing both) to stay inside the rate limit
- One retained MQTT state message carries both sites
- 360° pointer problem resolved: **LED ring** for the compass (handles two aircraft with no extra mechanism), **servo** for the audibility needle (slow, singular). A needle can only point at one thing
- Royal Docks projected with `penalty = 18.0 * closeness` and flagged `"modelled": True`; the firmware **blinks the bar** when the displayed figure is modelled

Also on 3 Dec:
- QEOP outline reconstructed from 377 geojson points → `qeop-outline.svg`. Extent 1,341 m E–W × 2,317 m N–S; the file states 1,214,014 m². Recovered ring covers ~87%, with the missing 1.7 km drawn as a dashed chord
- `AICADGIS_mesh_model.gltf` confirmed as **EPSG:3857 Web Mercator metres**, verified to the centimetre against the geojson — a real-world anchor for the twin
- Device redesigned as a turntable: `sky3/project/` — Main (78), States (195), Build (76)
- **Final concept drawn by hand** (Namita): compass band with the plane icon, light-intensity ring, grooves, tonearm and the QEOP / Royal Docks switch (README Figures 2–3). The digital concept board was not used.


**And the finding that reversed the project.** London City Airport: 50,992 flights in 2025, ~140/day, 24-hour weekend curfew (1pm Saturday → 12:30pm Sunday) since the 1986 planning permission. But flightpathnoise.com lists **Stratford among the quietest areas, off the tightest departure lines.**

Which breaks "aircraft steal the Park's quiet". The claim flipped to:

> **The Olympic Park is a refuge. Five kilometres east, it isn't.**

Better finding. Makes the switch the argument rather than a feature.

### 4 Dec — parts
Full build doc written. Three decisions that change the order:

1. **MAX9814 rejected.** Its automatic gain control turns gain down as sound rises, so a shout and a clap read nearly the same — it would flatten the exact difference the device exists to show.
2. **INMP441 adopted.** Datasheet sensitivity −26 dBFS at 94 dB SPL gives `dB SPL = dBFS + 120`, ±3 dB. Citable decibels instead of arbitrary units. MAX4466 bought as the analog fallback.
3. **No battery.** 5V 3A mains. The device needs WiFi, so it was never portable.


### 7 Dec — AR twin built
Image-tracked AR in the phone browser: A-Frame + MindAR, anchored to a printed Skydom sticker. Sticker redesigned in the project palette (orange, cobalt, off-white) and compiled to `skydom.mind`. Detection tested in a headless browser against a fake camera: locks in 1–2 s, flat and at an angle.
- Professor's `ExtrudeModelQEOP.gltf` (1,019 buildings) merged into one mesh for phones, sitting on the sticker
- Scale found: **≈35 m per unit**, calibrated on the London Stadium and Westfield footprints
- Laser-cut base files from the same footprints (170 × 250 mm) and from the MDC boundary
- Live aircraft layer: heading, callsign, altitude, trail; compass ring N/E/S/W; demo fallback

### 8 Dec — AR on a real phone, live data
- First phone test (05:32): tracking works; buildings read flat, flights demo-only (Figure 9)
- **Every flight API blocks browser requests** (CORS; airplanes.live 403; OpenSky allows only its own site). Fix: a Cloudflare Worker relay forwarding only flight-data hosts. Result: `LIVE · 15 planes · adsb.lol via proxy`
- Heights ×10 with shaded walls (median building ~6 m was invisible); 180 buildings with under one storey of height data raised to 3 m
- Landmark labels: London Stadium, Aquatics Centre, UCL East, Westfield, VeloPark (N), Here East (W). UCL East marks the site only; the model predates Marshgate
- Model 1.5× the sticker; black base at 50%; N badge on the sticker for alignment
- Published at `ar/` in the group repo

---

## Decisions reversed

Worth keeping — the report asks what didn't work.

| Decision | Reversed to | When | Why |
| --- | --- | --- | --- |
| BirdNET-Go species ID | Plain sound-level mic | 1 Dec | Scope, and a level is what the formula needs |
| Single needle as compass | LED ring + separate needle | 3 Dec | A needle can't show two aircraft |
| Aircraft mask birdsong at QEOP | QEOP is a refuge; Royal Docks isn't | 3 Dec | Stratford is off the departure lines |
| MAX9814 microphone | INMP441 | 4 Dec | AGC destroys level measurement |
| Historical layers (dinosaurs, colonial-era) | Dropped | — | No dinosaur-bearing strata here. QEOP sits on London Clay under Devensian gravels; chalk beneath |
| Babylon.js twin on a screen | Phone AR anchored to a sticker | 7 Dec | The device has a physical object to anchor to; no app install |
| Flight data fetched straight from the browser | Through our own Cloudflare Worker relay | 8 Dec | All four flight APIs block web pages (README Figure 10) |
| Flat solid-colour city model | Shaded walls, ×10 heights, 50% black base | 8 Dec | Median building is ~6 m; at sticker scale the 3D was invisible (README Figure 9) |

---

## What has not happened

The honest section. Each of these is a real risk to the mark.

1. **The plane survey has never been run** — proposed 21 Nov, 13 days ago. It needs no hardware, only a laptop running `skydom_poller.py --log`. It alone answers whether planes pass over QEOP, at what rate, at what altitude, and how often two overlap. This weekend covers the LCY curfew, which is a free controlled experiment.
2. **No sound has been measured anywhere** — not in the Park, not in the Royal Docks.
3. **The Royal Docks figure is modelled**, and the drama lives at the site with no sensor. One afternoon with the same mic fixes it.
4. **Nothing has been printed.** All printers were busy at the last attempt.
5. **No component has been wired.** The code compiles; none of it has met hardware.
6. **Unconfirmed admin:** broker credentials (username / password / topic prefix), which board the course issued, whether the GitHub repo exists, whether the Group Work Form is in.
7. ~~ExtrudeModelQEOP.gltf scale unknown~~ **Solved 7 Dec:** ≈35 m per unit.es per unit still to be found by aligning it to the AICADGIS boundary.
8. **Showcase-day data path undecided.** UCL WiFi in a room of a hundred people is a real failure mode. A replay mode reading the logged CSV is the insurance, and it isn't built.
9. **The AR's sensor panel shows demo values.** It needs the device's \<prefix>/state` topic and broker login to show real readings.`

---

## Code inventory

| Path | Lines | State |
| --- | --- | --- |
| `skydom-v2/pi/skydom_poller.py` | 328 | **Current.** Unit tested, never run against the live API for more than a spot check |
| `skydom-v2/esp32/skydom/skydom.ino` | 284 | **Current.** Compiles on ESP8266 and ESP32 |
| `skydom-v2/esp32/skydom/config.h` | 33 | Git-ignored. `.example` ships |
| `skydom-bench/skydom_bench.ino` | 243 | Superseded by v2, kept as the simpler bench target |
| `skydom-repo/pi/skydom_poller.py` | 529 | Superseded |
| `skydom-repo/esp32/skydom/skydom.ino` | 361 | Superseded |
| `skydom-repo/pi/test_skydom.py` | 150 | Passing: geometry, audibility table, two-site parse with overlap detection, empty sky |
| `skydom-repo/README.md` | 158 | 27 TODOs outstanding |
| `sky3/project/*.dc.html` | 349 | Device design, 3 boards |
| `ar/index.html` | ~420 | **Current.** AR twin, live flights, labels. Tested on iPhone Safari and Mac Chrome |
| `ar/proxy-worker.js` | 20 | **Live** at Cloudflare Workers; forwards flight-data hosts only |
| `ar/qeop.glb` | 1 MB | Professor's model, merged, min height 3 m |
| `ar/skydom.mind` | — | Compiled image target; recompile if the sticker artwork changes |

---

## Next, in order

1. **Tonight:** `python3 skydom_poller.py --dry`, then `--log` through to Sunday. No hardware needed.
2. **Tonight:** test diffuser options with baking parchment at an 11 mm gap, before committing a four-hour print.
3. **Order parts** — the list is in the build doc. Spares of the £5 critical parts.
4. **Mon 8 Dec:** parts land. Microphone alone on the bench first, nothing else connected.
5. **Royal Docks**, one afternoon, same mic. Removes the project's biggest criticism.
6. Print only once the bench rig works end to end.

---

## TODO for the report

- [ ] Individual contributions — who did what (required by the brief)
- [ ] Source URLs for the CAA 2025 movement figures and the LCY curfew planning condition
- [ ] Citation for the 75 dB robin source level — state it as an assumption
- [x] Declare the altitude compression factor used in the twin (README §9)
- [ ] Credit every borrowed birdsong recording (xeno-canto is CC-licensed with attribution)
- [ ] State whether dB readings are absolute (INMP441 datasheet, ±3 dB) or relative
