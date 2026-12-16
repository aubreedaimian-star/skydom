# Skydom firmware

`skydom_v3/` is the device. `skydom_magnet_test/` is a standalone rig that does
nothing but move the servo, for checking whether the magnet drags the plane —
it runs no Wi-Fi, no DFPlayer and no LEDs, so if the arm moves there but not in
the full firmware, the fault is power, not torque.

## Before you flash
1. Board: **ESP32 Dev Module**. esp32 core **2.0.17**, not 3.x.
2. `cp skydom_v3/config.example.h skydom_v3/config.h` and fill it in.
3. Check the boot banner says the version you expect. Every version from v10 to
   v12.2 printed "v10", and a whole morning went into debugging a board that was
   running something else.

## Version history
- **v13.5** inner ring breathes when masked; three selectable bird palettes (`C`)
- **v13.4** inner ring colour = which bird, brightness = how audible
- **v13.3** `R` rebuilds the audio link in place; automatic stale guard
- **v13.2** bird volume floor raised to 22; live ducking depth with `b<n>`
- **v13.1** buttons no longer go dead after a track plays once
- **v13.0** sky ring idle glow, so empty sky is not mistaken for dead pixels
- **v12.x** honest version strings, whole-compass servo sweep, ring zones,
  demo mode, forced tonearm-down restored
