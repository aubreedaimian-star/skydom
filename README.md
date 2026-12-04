# Skydom

What's in the sky above the Park right now?

CASA0019 data device.

## Data

Three live feeds, joined into one stream:

| Feed | Source |
|---|---|
| Planes | airplanes.live |
| Birds | BirdNET listener on MQTT |
| Weather | Open-Meteo |

## Run

```
pip install -r requirements.txt
python stream.py
```

Set `MQTT_HOST`, `MQTT_PORT`, `MQTT_USER` and `MQTT_PASS` for your broker.
The joined JSON is published to `skydom/stream`.
