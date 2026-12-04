"""Join planes, birds and weather into one MQTT stream."""
import json
import math
import os
import time
from collections import deque
from urllib.request import Request, urlopen

import paho.mqtt.client as mqtt

LAT = float(os.getenv("LAT", "51.5430"))
LON = float(os.getenv("LON", "-0.0130"))
RADIUS_NM = int(os.getenv("RADIUS_NM", "3"))

MQTT_HOST = os.getenv("MQTT_HOST", "localhost")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_USER = os.getenv("MQTT_USER")
MQTT_PASS = os.getenv("MQTT_PASS")
BIRD_TOPIC = os.getenv("BIRD_TOPIC", "birdnet")
OUT_TOPIC = os.getenv("OUT_TOPIC", "skydom/stream")

PLANE_URL = f"https://api.airplanes.live/v2/point/{LAT}/{LON}/{RADIUS_NM}"
WEATHER_URL = (
    "https://api.open-meteo.com/v1/forecast"
    f"?latitude={LAT}&longitude={LON}"
    "&current=weather_code,cloud_cover,wind_speed_10m"
)

PLANE_EVERY = 5
WEATHER_EVERY = 600
BIRD_WINDOW = 600

birds = deque()


def get_json(url):
    request = Request(url, headers={"User-Agent": "skydom"})
    with urlopen(request, timeout=10) as response:
        return json.load(response)


def locate(plane):
    """Distance, bearing and elevation of a plane seen from the device."""
    lat1, lat2 = math.radians(LAT), math.radians(plane["lat"])
    dlat = lat2 - lat1
    dlon = math.radians(plane["lon"] - LON)
    a = math.sin(dlat / 2) ** 2 + math.cos(lat1) * math.cos(lat2) * math.sin(dlon / 2) ** 2
    distance = 2 * 6371000 * math.asin(math.sqrt(a))
    y = math.sin(dlon) * math.cos(lat2)
    x = math.cos(lat1) * math.sin(lat2) - math.sin(lat1) * math.cos(lat2) * math.cos(dlon)
    altitude = plane["alt_baro"] * 0.3048
    return {
        "callsign": (plane.get("flight") or plane.get("hex", "")).strip(),
        "distance_km": round(distance / 1000, 2),
        "bearing_deg": round(math.degrees(math.atan2(y, x))) % 360,
        "elevation_deg": round(math.degrees(math.atan2(altitude, distance))),
        "altitude_m": round(altitude),
    }


def read_planes():
    airborne = [
        locate(p)
        for p in get_json(PLANE_URL).get("ac", [])
        if "lat" in p and "lon" in p and isinstance(p.get("alt_baro"), (int, float))
    ]
    nearest = min(airborne, key=lambda p: p["distance_km"], default=None)
    return {"count": len(airborne), "nearest": nearest}


def sky_state(code, cloud, wind):
    if code >= 95:
        return "storm"
    if 51 <= code <= 86:
        return "rain"
    if wind >= 30:
        return "wind"
    if cloud >= 50 or code in (45, 48):
        return "cloud"
    return "clear"


def read_weather():
    now = get_json(WEATHER_URL)["current"]
    code, cloud, wind = now["weather_code"], now["cloud_cover"], now["wind_speed_10m"]
    return {
        "state": sky_state(code, cloud, wind),
        "code": code,
        "cloud_cover": cloud,
        "wind_kmh": wind,
    }


def read_birds(now):
    while birds and now - birds[0][0] > BIRD_WINDOW:
        birds.popleft()
    return {"calls_10min": len(birds), "latest": birds[-1][1] if birds else None}


def on_connect(client, userdata, flags, reason_code, properties):
    print("MQTT:", reason_code)
    client.subscribe(BIRD_TOPIC)


def on_message(client, userdata, message):
    if message.retain:
        return
    try:
        data = json.loads(message.payload)
        bird = {"name": data["CommonName"], "confidence": data["Confidence"]}
    except (ValueError, KeyError, TypeError):
        return
    birds.append((time.time(), bird))


def safely(read, fallback):
    try:
        return read()
    except Exception as error:
        print(f"{read.__name__} failed: {error}")
        return fallback


def main():
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    if MQTT_USER:
        client.username_pw_set(MQTT_USER, MQTT_PASS)
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(MQTT_HOST, MQTT_PORT)
    client.loop_start()

    weather, weather_due = None, 0
    while True:
        now = time.time()
        if now >= weather_due:
            weather = safely(read_weather, weather)
            weather_due = now + (WEATHER_EVERY if weather else 30)
        payload = {
            "time": int(now),
            "planes": safely(read_planes, None),
            "weather": weather,
            "birds": read_birds(now),
        }
        client.publish(OUT_TOPIC, json.dumps(payload), retain=True)
        time.sleep(PLANE_EVERY)


if __name__ == "__main__":
    main()
