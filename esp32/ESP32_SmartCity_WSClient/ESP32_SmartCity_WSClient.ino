/* ==================================================================
   VEGA SMART CITY — ESP32 WebSocket CLIENT
   ==================================================================
   This REPLACES ESP32_SmartCityDashboard_2.ino's own Wi-Fi access
   point + local web server. Instead, the ESP32 now:

     1. Joins your normal Wi-Fi network (STA mode) so it has internet
        access.
     2. Opens a WebSocket connection to your Node.js server hosted on
        Render.com (wss://YOUR-APP.onrender.com/ws?role=device).
     3. Forwards commands received over that socket straight to the
        Aries board over UART, exactly like the old handleCmd() did.
     4. Forwards Aries' "<SENSOR,...>" broadcasts back up the socket
        as plain text, exactly like the old lastTemp/lastHum/lastSoil
        parsing did — except now the SERVER does the parsing and
        rebroadcasts JSON to every connected browser.

   Any phone/laptop anywhere on the internet can now open your
   Render URL and control the display — not just devices on the
   ESP32's own hotspot.

   LIBRARY NEEDED (Library Manager): "WebSockets" by Markus Sattler
   (Links2004/arduinoWebSockets) — install this in addition to the
   ESP32 core's built-in WiFi.h.

   WIRING: unchanged from before.
     Aries TX1 -> ESP32 GPIO27 (RX)
     Aries RX1 -> ESP32 GPIO26 (TX)
     Aries GND -> ESP32 GND (required)
   ================================================================== */

#include <WiFi.h>
#include <WebSocketsClient.h>

// --- WI-FI (STA mode — join your existing network) ---
const char* WIFI_SSID = "BharatIoT2.4Ghz";
const char* WIFI_PASS = "Dream@connectivity123";

// --- RENDER SERVER ---
// Use the host WITHOUT "https://" or a trailing slash, e.g.:
//   const char* SERVER_HOST = "vega-smartcity.onrender.com";
const char* SERVER_HOST = "YOUR-APP-NAME.onrender.com";
const uint16_t SERVER_PORT = 443;               // Render terminates TLS on 443
const char* SERVER_PATH = "/ws?role=device";     // add "&token=YOUR_TOKEN" if you set AUTH_TOKEN on the server
const bool USE_SSL = true;                       // Render requires SSL (wss://)

WebSocketsClient webSocket;

// Dedicated UART-2 link to the Aries board (unchanged).
HardwareSerial ariesLink(2);
#define ARIES_RX_PIN 27
#define ARIES_TX_PIN 26
String ariesRxBuffer = "";

void setup() {
  Serial.begin(115200);
  ariesLink.begin(115200, SERIAL_8N1, ARIES_RX_PIN, ARIES_TX_PIN);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Wi-Fi connected, IP: ");
  Serial.println(WiFi.localIP());

  if (USE_SSL) {
    webSocket.beginSSL(SERVER_HOST, SERVER_PORT, SERVER_PATH);
  } else {
    webSocket.begin(SERVER_HOST, SERVER_PORT, SERVER_PATH);
  }
  webSocket.onEvent(onWsEvent);
  webSocket.setReconnectInterval(3000); // auto-reconnect if Render's free tier sleeps/restarts
}

void loop() {
  webSocket.loop();
  pollAriesSensorBroadcast();
}

// --------------------------------------------------
// WebSocket events: connection status + incoming commands from the
// server (originally typed/tapped by a browser dashboard).
// --------------------------------------------------
void onWsEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.println("WebSocket connected to server");
      break;
    case WStype_DISCONNECTED:
      Serial.println("WebSocket disconnected, retrying...");
      break;
    case WStype_TEXT: {
      // payload is the raw command string, e.g. "4", "SPEED:30",
      // "COLOR:FF00AA", "FIGURE:2", "FESTIVAL:1", "TEXTSIZE:2",
      // or free-text "WORD1 WORD2 WORD3" — forward verbatim to Aries,
      // identical to the old handleCmd()'s ariesLink.println(cmd).
      String cmd = String((char*)payload).substring(0, length);
      cmd.trim();
      if (cmd.length() > 0 && cmd.length() <= 64) {
        ariesLink.println(cmd);
      }
      break;
    }
    default:
      break;
  }
}

// --------------------------------------------------
// Reads Aries' periodic "<SENSOR,TEMP:24.0,HUM:55,SOIL:42>" broadcast
// and relays the inner frame straight up the WebSocket. The Node
// server does the TEMP/HUM/SOIL parsing now (see server.js).
// --------------------------------------------------
void pollAriesSensorBroadcast() {
  while (ariesLink.available() > 0) {
    char c = ariesLink.read();
    if (c == '<') {
      ariesRxBuffer = ""; // start of a new frame
    } else if (c == '>') {
      if (ariesRxBuffer.startsWith("SENSOR") && webSocket.isConnected()) {
        webSocket.sendTXT(ariesRxBuffer);
      }
      ariesRxBuffer = "";
    } else {
      ariesRxBuffer += c;
      if (ariesRxBuffer.length() > 80) ariesRxBuffer = ""; // guard against junk
    }
  }
}
