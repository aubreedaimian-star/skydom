# Skydom AR

Point a phone at the Skydom sticker and the QEOP site model appears on it, with a live sensor panel.
Built with MindAR (image tracking) + A-Frame, the same stack family as the CASA0017 PinkBox workshop.

## Files
- `index.html` - the AR page
- `skydom.mind` - compiled image target (made from `skydom-target.png`; recompile if you change the sticker)
- `skydom-target.png` - the target artwork
- `skydom-sticker-print-90mm.png` - print file, 90 mm square at 300 dpi with a white cut margin
- `qeop.glb` - the professor's QEOP building model (1,019 buildings), merged into one mesh for phones, heights x4 so they read at sticker size, on a cobalt base. Tallest buildings shade toward orange.

## Run it on a phone
Camera access needs HTTPS, so host it:
1. Push this folder to a GitHub repo, then Settings > Pages > deploy from `main`.
2. Open `https://<username>.github.io/<repo>/` on the phone and allow the camera.

For testing on a laptop, VS Code Live Server on localhost works too, using the webcam.

## Printing the sticker
- Print **matte** (no gloss or laminate; glare kills tracking). 
- Keep it flat and fully visible, with good even light.
- 90 mm is the minimum; bigger tracks from further away.

## Adding the QEOP model (Blender)
1. Import the site model.
2. Delete what the phone doesn't need (hidden layers, interiors, tiny details).
3. Add a **Decimate** modifier until the whole thing is under ~100k triangles, then apply it.
4. File > Export > glTF 2.0, format **glTF Binary (.glb)**, with "Apply Modifiers" ticked.
5. Save as `qeop.glb` next to `index.html`. Aim for under 5 MB.
The page auto-scales the model to the sticker's width and sits it on the surface, so export units don't matter.

## Making live flights work (Cloudflare relay, ~10 min, free)
Flight feeds block requests from web pages ("Load failed" in `?debug`). A tiny relay fixes that:
1. Sign up at dash.cloudflare.com (free) > Workers & Pages > Create > Create Worker > name it `skydom-flights` > Deploy.
2. Edit code > replace everything with the contents of `proxy-worker.js` > Deploy.
3. Copy its URL (like `https://skydom-flights.<you>.workers.dev`) and set in `index.html`:
   `const FLIGHT_PROXY = "https://skydom-flights.<you>.workers.dev/?url=";`
4. Commit and push. `?debug` should now say `LIVE · N planes · adsb.lol via proxy`.
Without it, the page also tries two public relays (allorigins, corsproxy). They may work, but they are shared and unreliable, so don't rely on them for the presentation.

## Changing the look
Top of `index.html`: `SITE_SCALE` (model size vs the sticker, default 1.5), `BASE_COLOR`, `BASE_OPACITY`, `BUILDING_LOW`, `BUILDING_HIGH`, `WALL_SHADE`, `HEIGHT_X` (height exaggeration, default 10).
Landmark labels are the `LANDMARKS` list right below: name, lat, lon, pin height. UCL East is placed by coordinates; the model's building data predates Marshgate/One Pool Street, so there's no building under that pin.
Buildings with less than one storey of height in the source data are raised to 3 m.

## Live flights over QEOP
Planes within 20 nautical miles fly over the model in real time: heading, altitude label, and a fading trail.
- **Place the sticker with its top (the N badge) pointing north.** Use any phone compass app once. The sticker is the map, so it doesn't need the phone's compass after that.
- Data: free ADS-B feeds, tried in order: adsb.lol, airplanes.live, adsb.fi. Updates every 5 s; motion is smoothed between updates.
- Distance is squashed beyond the park so far-away planes still fit around the model. Height is squashed too: low London City approaches fly just above the buildings, cruising jets higher up.
- Add `?debug` to the URL to see which feed answered, or why each one failed.
- If none of the feeds answer, it switches to two labelled DEMO flights. For a guaranteed demo, open the page with `?demo=1` at the end of the URL.
- Scanning tip: start roughly above the sticker, then tilt. Detection is easiest near top-down; once locked it keeps tracking at an angle.

## Live sensors
In `index.html`, set `SENSOR_MODE = "mqtt"` and change `MQTT_TOPIC` to the topic the board publishes on.
The last part of each topic becomes the label, e.g. `.../skydom/temperature` shows as `temperature: 21.4`.
Check the broker WebSocket port with the module notes; the ports in the file are a guess.

## Laser-cut base
- `qeop-buildings-lasercut-250mm.svg` - 170 x 250 mm: blue = engrave building footprints, red = cut the base. Same footprint as the AR model, so physical and AR line up.
- `qeop-boundary-lasercut-250mm.svg` - alternative: just the park boundary outline.
Check your lab's colour and line-weight rules before cutting.

## (Optional) Rebuilding the model with BlenderGIS
1. Install BlenderGIS: download the repo zip from github.com/domlysz/BlenderGIS, then Blender > Edit > Preferences > Add-ons > Install > pick the zip > enable "3D View: BlenderGIS".
2. GIS menu > Import > Shapefile/GeoJSON > `mdc-boundary-post-consultation-2024.geojson`. Set the CRS to a metric one (EPSG:27700, British National Grid).
3. GIS menu > Get OSM > tick "Buildings", with "extrude building" on. It pulls building footprints and heights inside the view extent.
4. Optional: GIS > Get elevation (SRTM) for terrain (QEOP is fairly flat, so it's skippable).
5. Delete buildings outside the boundary, add a Decimate modifier if the model is over ~100k triangles, then export as glTF Binary (.glb) to replace `qeop.glb`.
