#include <WiFi.h>
#include <WebServer.h>

// ================= CREDENTIALS =================
const char* AP_SSID   = "SMART_GARBAGE_TRUCK";
const char* AP_PASS   = "12345678";

const char* AUTH_USER = "TRUCK";
const char* AUTH_PASS = "12345678";

WebServer server(80);

// Hardware Serial 2 pins on ESP32 (TX2 = GPIO 17, RX2 = GPIO 16)
#define RXD2 16
#define TXD2 17

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>Smart Garbage Truck</title>
  <style>
    body { font-family: sans-serif; background: #121212; color: #fff; text-align: center; margin: 0; padding: 15px; }
    h2 { color: #00e676; margin-bottom: 5px; }
    .status-badge { display: inline-block; padding: 6px 16px; border-radius: 20px; font-weight: bold; margin-bottom: 15px; background: #333; }
    .btn-grid { display: grid; grid-template-columns: repeat(3, 80px); grid-gap: 12px; justify-content: center; margin: 20px auto; }
    button { background: #1e1e1e; color: #fff; border: 2px solid #00e676; border-radius: 12px; font-size: 18px; font-weight: bold; padding: 18px 0; touch-action: manipulation; cursor: pointer; }
    button:active { background: #00e676; color: #000; }
    .stop-btn { background: #d50000; border-color: #ff1744; color: white; }
    .mode-container { display: flex; justify-content: center; gap: 15px; margin: 15px auto; }
    .mode-btn { border-radius: 8px; padding: 12px 20px; font-size: 15px; border: 2px solid #2979ff; }
    .active-mode { background: #2979ff; color: white; }
    .action-btn { background: #ff9100; border-color: #ff6d00; width: 260px; padding: 14px 0; font-size: 16px; margin: 10px auto; display: block; }
  </style>
</head>
<body>
  <h2>GARBAGE COLLECTOR</h2>
  <div id="modeStatus" class="status-badge">Mode: MANUAL</div>

  <div class="mode-container">
    <button class="mode-btn active-mode" id="btnManual" onclick="setMode('M')">MANUAL</button>
    <button class="mode-btn" id="btnAuto" onclick="setMode('A')">AUTOMATIC</button>
  </div>

  <div class="btn-grid" id="controls">
    <div></div>
    <button onclick="sendCmd('F')">&#9650;<br>FWD</button>
    <div></div>
    <button onclick="sendCmd('L')">&#9664;<br>LEFT</button>
    <button class="stop-btn" onclick="sendCmd('S')">&#9632;<br>STOP</button>
    <button onclick="sendCmd('R')">&#9654;<br>RGHT</button>
    <div></div>
    <button onclick="sendCmd('B')">&#9660;<br>REV</button>
    <div></div>
  </div>

  <button class="action-btn" onclick="sendCmd('K')">&#128465; TRIGGER SCOOP</button>

  <script>
    function sendCmd(c) { fetch('/control?cmd=' + c); }
    function setMode(m) {
      fetch('/setmode?mode=' + m).then(() => {
        document.getElementById('modeStatus').innerText = "Mode: " + (m === 'A' ? "AUTOMATIC" : "MANUAL");
        if(m === 'A') {
          document.getElementById('btnAuto').classList.add('active-mode');
          document.getElementById('btnManual').classList.remove('active-mode');
          document.getElementById('controls').style.opacity = '0.3';
        } else {
          document.getElementById('btnManual').classList.add('active-mode');
          document.getElementById('btnAuto').classList.remove('active-mode');
          document.getElementById('controls').style.opacity = '1.0';
        }
      });
    }
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  if (!server.authenticate(AUTH_USER, AUTH_PASS)) return server.requestAuthentication();
  server.send(200, "text/html", INDEX_HTML);
}

void handleControl() {
  if (!server.authenticate(AUTH_USER, AUTH_PASS)) return server.requestAuthentication();
  String cmd = server.arg("cmd");
  if (cmd.length() > 0) {
    Serial2.print(cmd[0]); // Send single character over UART to Arduino
  }
  server.send(200, "text/plain", "OK");
}

void handleSetMode() {
  if (!server.authenticate(AUTH_USER, AUTH_PASS)) return server.requestAuthentication();
  String mode = server.arg("mode");
  if (mode.length() > 0) {
    Serial2.print(mode[0]); // 'A' or 'M'
  }
  server.send(200, "text/plain", "OK");
}

// void setup() {
//   Serial.begin(115200);
//   Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2); // Link to Arduino Uno Serial

//   WiFi.softAP(AP_SSID, AP_PASS);
//   server.on("/", handleRoot);
//   server.on("/control", handleControl);
//   server.on("/setmode", handleSetMode);
//   server.begin();
// }

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

void setup() {
  // Disable software brownout reset trigger so it won't crash on minor dips
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  WiFi.softAP(AP_SSID, AP_PASS);
  
  // Cut Wi-Fi TX power from 20dBm to 11dBm to eliminate current spikes
  WiFi.setTxPower(WIFI_POWER_11dBm);

  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.on("/setmode", handleSetMode);
  server.begin();
}

void loop() {
  server.handleClient();
}