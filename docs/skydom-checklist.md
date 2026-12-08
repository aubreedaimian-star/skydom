# Skydom — build checklist

**CASA0019 · DATA WIZARDS · Showcase Thu 17 Dec 2026 · target: built and tested by Fri 11 Dec**

Tick items as they are done (`- [x]`). Specs come from the README; items marked *(decide)* are open design choices.

---

## Status

| Item | Target | Status |
| --- | --- | --- |
| AR twin: sticker, QEOP model, live flights, labels | Tue 8 Dec | Done, live at `ar/` |
| Flight relay (Cloudflare Worker) | — | Done |
| Sensors ordered | Mon 7 Dec | Done |
| Poller + ESP32 firmware pushed to repo | Tue 8 Dec | Code exists in `skydom-v2/`, not pushed |
| Print model CAD v1 (base, column, top plate, needle, tonearm, plane icon) | Tue 8 Dec | Not started |
| STL sent to print | Wed 9 Dec | Not started |
| Each component bench-tested alone | Wed 9 Dec | Waiting on parts |
| Prints fit-checked, reprint if wrong | Thu 10 Dec | Not started |
| Mic driving the servo (the core demo) | Thu 10 Dec | Not started |
| Final assembly, 20 min soak test, demo video | Fri 11 Dec | Not started |
| README, leaflet, references | Mon 14 – Tue 15 Dec | Not started |

---

## 1. Code

- [ ] Find the `skydom-v2/` code (poller 328 lines, firmware 284 lines, `config.h.example`, `test_skydom.py`) — who has it?
- [ ] Push it to the repo as `pi/` and `esp32/skydom/`, after checking `.gitignore` excludes `pi/skydom.env` and `esp32/skydom/config.h`
- [ ] Fill `config.h`: WiFi, broker username and password, topic prefix
- [ ] Pin map in firmware matches the wiring (tonearm pot on GPIO 34, an ADC1 pin)
- [ ] `python3 test_skydom.py` passes offline
- [ ] `skydom_poller.py --dry` works against the live flight API, then publish for real
- [ ] Firmware: mic → dB SPL → audible distance → servo needle
- [ ] Firmware: LED ring compass from aircraft bearings, LED 0 = north, brightness by closeness
- [ ] Firmware: tonearm scrubs the logged day; switch changes site; bar blinks when a value is modelled
- [ ] Firmware: servo `detach()` once settled so it stops buzzing
- [ ] Firmware: DFPlayer audio plays *(or cut it — decide)*
- [ ] Replay mode from the logged CSV, in case showcase WiFi fails (not built yet)
- [ ] AR sensor panel switched from demo values to the real `<prefix>/state` topic
- [ ] Library versions recorded (PubSubClient, ArduinoJson 7, Adafruit NeoPixel, Servo, paho-mqtt)
- [x] AR twin (`ar/index.html`), image target, QEOP model, live flights, landmark labels
- [x] Flight relay `ar/proxy-worker.js` deployed

## 2. Electronics and schematic

- [ ] Bench-test in order: mic → servo → mic driving servo → LED ring → switch and tonearm → audio
- [ ] Schematic with pin numbers (Fritzing or KiCad), saved as `docs/img/05-wiring.png`
- [ ] One common ground between the 5V supply and the ESP32
- [ ] 1000 µF capacitor across the LED ring power, close to the ring
- [ ] 1N4001 diode in series with the LED ring +5V
- [ ] 470 Ω on the LED data line; 1 kΩ in series with DFPlayer RX
- [ ] LEDs and servo powered from the 5V 3A supply, never the ESP32's 5V pin
- [ ] Move from breadboard to soldered protoboard once everything works
- [ ] Strain relief where the power cable exits the back
- [ ] MAX4466 analog mic ready as fallback if the INMP441 fails

## 3. Physical build: the turntable

- [ ] Measure real parts before CAD: LED ring inner/outer diameter, servo body, pot shaft, switch, ESP32, DFPlayer, speaker
- [ ] Base box CAD: holds ESP32, servo, DFPlayer, speaker; speaker grille; cable exit at the back; M3 screw bosses
- [ ] Central support *(decide)*: hollow printed column from base floor to top-plate underside, M3-screwed, with a shelf that seats the LED ring; wires run up inside
- [ ] LED ring seat: facing up, inset 2 mm inside the window, 10–12 mm air gap below the diffuser
- [ ] Top plate: white PLA, 2 mm, window cut as a ring, 1 mm rebate for the diffuser
- [ ] Diffuser gap test with baking parchment (10–12 mm) before printing anything
- [ ] Frosted acrylic diffuser ring, 2 mm, laser-cut with groove lines engraved — book the Pool Street laser cutter
- [ ] Needle pointer: printed arm on the servo horn, mounted behind as planned, plus a 0–40 m scale
- [ ] Flight icon: print the plane icon *(decide: on the ring at north, or on the top plate)*
- [ ] Tonearm: printed arm press-fit on the pot shaft; marks from 05:00 (outer) to midnight (inner)
- [ ] Switch mount labelled QEOP / Royal Docks
- [ ] North marker on the top plate, aligned with LED 0
- [ ] AR sticker placement on or beside the device, matte, N badge pointing north
- [ ] Laser-cut QEOP base (`ar/qeop-buildings-lasercut-250mm.svg`, 170 × 250 mm) if part of the display
- [ ] Print settings recorded: printer, filament, slicer, layer height, infill
- [ ] Fit-check every print with real parts; reprint what fails
- [ ] Final assembly with screws or heat-set inserts

## 4. Data and evaluation

- [ ] Plane survey: `skydom_poller.py --log` for 24 h or more (proposed 21 Nov, never run)
- [ ] Measure sound at QEOP with the device's mic
- [ ] Measure sound at the Royal Docks (one afternoon removes the "modelled" caveat)
- [ ] LCY weekend-curfew result written into the README
- [ ] Plan for logging questions asked at the showcase

## 5. Documentation and submission

- [ ] Create `docs/img/` — none of the README's figures exist yet
- [ ] Figures 01, 02, 04, 05, 06 (prototype, concept, block diagram, wiring, print stack)
- [x] Figures 07–10 for the AR (feature, sticker, first test, CORS evidence)
- [ ] README AR section updated: A-Frame + MindAR stack, compression formulas, 35 m/unit scale
- [ ] Clear the README's TODO markers (about 27)
- [ ] Leaflet `index.html` (described in the README, missing from the repo)
- [ ] Aubree enables GitHub Pages: `main` / `/ (root)`
- [ ] Photos of the finished device and a short demo video
- [ ] Contributions paragraph per member
- [ ] Verify every reference (CAA statistics, LCY curfew, papers with DOIs); credit mood-board images; credit adsb.lol (ODbL)
- [ ] Generative AI statement; `LICENSE` file; Group Work Form submitted

---

## Lab pickup list

### Electronics

- [ ] ESP32 dev board + USB data cable, 1
- [ ] MG90S servo (metal gear), 1 + 1 spare, with horns and screws
- [ ] WS2812B LED ring, 24–30 LEDs, 1
- [ ] 10 kΩ linear potentiometer, 6 mm shaft, 1 + 1 spare
- [ ] SPDT toggle switch, 1
- [ ] DFPlayer Mini + microSD card + speaker (8 Ω, 0.5–3 W), 1 each
- [ ] 5V 3A power supply + DC barrel jack socket, 1
- [ ] 1000 µF electrolytic capacitor, 6.3 V or higher, 2
- [ ] 1N4001 diode, 2
- [ ] Resistors: 470 Ω × 2, 1 kΩ × 2
- [ ] Breadboard + jumper wires (male-male, male-female)
- [ ] Protoboard for the final soldered version, 1
- [ ] Hook-up wire, 22 AWG, 3 colours (red 5V, black GND, data)
- [ ] Solder, heat-shrink, cable ties
- [ ] INMP441 if not in the order; MAX4466 as fallback

### Fabrication

- [ ] White PLA (top plate, needle, tonearm, plane icon)
- [ ] Second PLA colour for the base *(decide)*
- [ ] Frosted acrylic sheet, 2 mm, for the diffuser ring
- [ ] Baking parchment for the gap test
- [ ] M3 screws (8–12 mm) + M3 heat-set inserts or nuts, ~12 each
- [ ] Standoffs for the ESP32 and protoboard
- [ ] Hot glue, double-sided foam tape
- [ ] Matte paper or sticker sheet for the AR target (90 mm or larger)

---

## Day by day

**Tue 8 Dec**
- [ ] Group: who has `skydom-v2/`, broker login + topic prefix, Pages on
- [ ] Push poller and firmware
- [ ] Diffuser gap test with parchment
- [ ] Book the laser cutter
- [ ] Collect parts from the lab

**Wed 9 Dec**
- [ ] Measure parts; CAD: base, column, top plate, needle, tonearm, plane icon
- [ ] STL to print by evening
- [ ] Bench-test each component as it arrives
- [ ] Start the plane survey logging

**Thu 10 Dec**
- [ ] Collect prints, fit-check, reprint overnight if wrong
- [ ] Laser-cut the diffuser ring
- [ ] Mic driving the servo working

**Fri 11 Dec**
- [ ] Final assembly + 20 min soak test
- [ ] Demo video and photos
- [ ] All code on GitHub

**Sat 12 Dec** — reprints and photos only, 3 h max · **Sun 13 Dec** — off

---

## Open questions for the group

- [ ] Who has the `skydom-v2/` folder?
- [ ] Broker login and topic prefix?
- [ ] Which ESP32 board — course-issued or our own?
- [ ] DFPlayer audio: keep or cut?
- [ ] Who runs the plane survey, on which laptop?
- [ ] Who measures sound at the Royal Docks, and when?
- [ ] Plane icon mount; needle pointer behind or in front?
- [ ] Group Work Form submitted?
