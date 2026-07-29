# VEGA Smart City

**A city-scale LED matrix and environmental sensor hub for the C‑DAC Aries V3 board — controlled live from a phone or laptop, anywhere on the internet.**

A 24×32 RGB LED matrix displays scrolling text, flags, an EQ animation, solid colors, festival light shows, procedural figures, and live temperature/humidity/soil readings. An ESP32 relays commands and telemetry over WebSocket through a small Node.js server, so control isn't limited to a local Wi‑Fi hotspot — the dashboard works from anywhere.

<p align="center">
  <img src="./assets/dashboard-screenshot.png" alt="VEGA Smart City web dashboard — live telemetry, display mode grid, scrolling text controls, color picker, figures, and festival lights" width="420">
</p>

---

## What it does

- **Drives a 24×32 WS2812B LED matrix** (3× 8×32 panels) with 9 display modes: off, scrolling text, flag, audio-style EQ, solid color, festival light shows, procedural figures, live temp/humidity, and live soil moisture.
- **Reads live sensors** — a DHT11 (temp/humidity) and a capacitive soil moisture probe — and streams readings to every connected browser in real time, no polling.
- **Controls it from any browser**, on any network, via a hosted WebSocket relay — not just devices joined to the display's own hotspot.
- **Pushes updates instantly**: mode changes, scroll speed, text size, custom colors, figures, and festival patterns all apply the moment you tap them.

## How it's wired together

```
Browser  <--WebSocket-->  Node relay server (Render.com)  <--WebSocket-->  ESP32  <--UART-->  Aries V3 + LED matrix + sensors
```

- The **ESP32** joins your normal Wi‑Fi as a client and connects out to the relay server — it's no longer its own access point.
- The **Node server** (hosted free on Render.com) relays sensor data out to every connected browser and commands back to the ESP32, over `wss://`.
- The **Aries V3** board drives the matrix, reads the sensors, and talks to the ESP32 over a dedicated UART link (`0`–`8` mode select, `SPEED:`, `COLOR:`, `FIGURE:`, `FESTIVAL:`, `TEXTSIZE:`, and free‑text words).

## Dashboard at a glance

| Panel | What it controls |
|---|---|
| **Live Telemetry** | Real-time temp (°C), humidity (%), and soil moisture (%), pushed the instant new readings arrive |
| **Display Mode** | Off · Scroll · Flag · EQ · Solid · Festival · Figures · Temp/Hum · Soil |
| **Scrolling Text** | Three custom words, adjustable scroll speed (static → fast), and text size (S/M/L/XL) |
| **Solid Color** | Preset swatches or a full custom color picker |
| **Figures** | Star, Heart, Diamond, Smiley, Tree — all drawn procedurally on the matrix |
| **Festival Lights** | Confetti, Rainbow, Comet, Twinkle animations |

## Repo structure

```
├── server.js               # WebSocket relay server (Express + ws)
├── package.json             # Server dependencies
├── public/
│   └── index.html            # The dashboard page shown above, served by the Node app
└── esp32/
    └── ESP32_SmartCity_WSClient.ino   # ESP32 sketch — WebSocket client to the relay
```

*(The Aries V3 firmware that drives the matrix and sensors and talks UART to the ESP32 lives alongside this repo — it's unchanged by the relay setup below.)*

---

## Using this repo

### 1. Deploy the relay server
Push this folder to a GitHub repo, then on [render.com](https://render.com) create a **New → Web Service** from it:
- Runtime: **Node** · Build: `npm install` · Start: `npm start`
- Optional but recommended: set an `AUTH_TOKEN` environment variable so strangers can't send commands to your display — Render's free URLs are public.

Render gives you a URL like `https://vega-smartcity.onrender.com`; open it and you should see the dashboard (sensors read `--` until the ESP32 connects).

> **Free tier note:** free Render services sleep when idle and take a few seconds to wake. The ESP32 sketch retries every 3s (`setReconnectInterval(3000)`), so it reconnects on its own — a paid instance avoids the wake delay if you want instant response at all times.

### 2. Flash the ESP32
Open `esp32/ESP32_SmartCity_WSClient.ino`, install the **WebSockets** library (Markus Sattler / Links2004), then set:
```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* SERVER_HOST = "YOUR-APP-NAME.onrender.com"; // no https://, no trailing slash
```
and if you set `AUTH_TOKEN` above, also:
```cpp
const char* SERVER_PATH = "/ws?role=device&token=YOUR_TOKEN";
```
Upload, and watch Serial for the assigned Wi‑Fi IP and `WebSocket connected to server`. Wiring to the Aries board (UART‑1 TX1/RX1 ↔ ESP32 GPIO26/27, plus GND) doesn't change.

### 3. Open the dashboard
Visit your Render URL from any phone or laptop — no shared Wi‑Fi required. Every control (modes, speed, color, figures, festival lights, text) works exactly as shown above, and sensor readings update live via push.

### Testing locally, without hardware
```bash
npm install
npm start
# visit http://localhost:3000
```
Simulate the ESP32 by connecting a WebSocket client to `ws://localhost:3000/ws?role=device` and sending `SENSOR,TEMP:24.0,HUM:55,SOIL:42`.
