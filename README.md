# VEGA Smart City — WebSocket relay on Render.com

## What changed vs. your current setup

Right now `ESP32_SmartCityDashboard_2.ino` runs its **own Wi-Fi
access point and web server** — a phone has to join the ESP32's
hotspot to control it, and only devices on that hotspot can connect.

This adds a **Node.js server you host on Render.com** that sits in
the middle:

```
Browser  <--WebSocket-->  Node server (Render.com)  <--WebSocket-->  ESP32  <--UART-->  Aries
```

- The **ESP32 becomes a WebSocket client**: it joins your normal
  Wi-Fi (not its own AP) and connects out to your Render server.
- **Browsers** anywhere on the internet load the dashboard page from
  your Render URL and connect via WebSocket too.
- The **Node server relays** sensor data from the ESP32 to every
  connected browser, and commands from browsers to the ESP32 —
  instantly, with no polling.

The Aries protocol (`0`-`8`, `SPEED:`, `COLOR:`, `FIGURE:`,
`FESTIVAL:`, `TEXTSIZE:`, free-text words) is completely unchanged.

## Files

- `server.js` — the relay server (Express + `ws`)
- `package.json` — dependencies
- `public/index.html` — the dashboard page, served by the Node app
- `esp32/ESP32_SmartCity_WSClient.ino` — replacement ESP32 sketch

## 1. Deploy the server to Render

1. Push this folder to a GitHub repo (Render deploys from Git).
2. On [render.com](https://render.com), click **New → Web Service**
   and connect that repo.
3. Settings:
   - **Runtime**: Node
   - **Build Command**: `npm install`
   - **Start Command**: `npm start`
   - **Instance Type**: Free is fine for testing
4. (Recommended) Add an environment variable `AUTH_TOKEN` set to a
   random string, so strangers on the internet can't send commands to
   your display. Render's free tier gives you a public URL, so
   anyone who finds it could control your matrix without this.
5. Deploy. Render gives you a URL like
   `https://vega-smartcity.onrender.com`.
6. Visit it in a browser — you should see the dashboard (sensors will
   show `--` until the ESP32 connects).

Render terminates TLS for you, so the public URL is `https://` and
the WebSocket endpoint is `wss://` — both handled automatically by
the code already.

**Free-tier note:** Render's free web services spin down after
inactivity and take a few seconds to wake on the next request. The
ESP32 sketch's `setReconnectInterval(3000)` handles this by retrying
every 3s. A paid instance avoids the sleep/wake delay if you want the
display to react instantly at all times.

## 2. Flash the updated ESP32 sketch

Open `esp32/ESP32_SmartCity_WSClient.ino`:

1. Install the **WebSockets** library by Markus Sattler
   (Library Manager → search "WebSockets" → Links2004/arduinoWebSockets).
2. Edit these lines near the top:
   ```cpp
   const char* WIFI_SSID = "YOUR_WIFI_SSID";
   const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
   const char* SERVER_HOST = "YOUR-APP-NAME.onrender.com"; // no https://, no trailing slash
   ```
3. If you set `AUTH_TOKEN` on Render, also update:
   ```cpp
   const char* SERVER_PATH = "/ws?role=device&token=YOUR_TOKEN";
   ```
4. Upload. Watch the Serial monitor — it should print the assigned
   Wi-Fi IP, then "WebSocket connected to server".

Wiring to the Aries board (UART-1 TX1/RX1 ↔ ESP32 GPIO26/27, plus
GND) is unchanged.

## 3. Use it

Open your Render URL from any phone or laptop — no need to be on the
same Wi-Fi as the ESP32 anymore. Mode buttons, speed slider, color
picker, figures, and festival lights all work the same as before;
sensor readings now update live via push instead of a 3-second poll.

## Local testing before deploying

```bash
npm install
npm start
# visit http://localhost:3000
```

You can simulate the ESP32 with any WebSocket client by connecting to
`ws://localhost:3000/ws?role=device` and sending text like
`SENSOR,TEMP:24.0,HUM:55,SOIL:42`.
