#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <DHT.h>

// --- Wi-Fi & DNS Configuration ---
const char* ssid = "Bissong-IoT-Station"; // Wi-Fi Network Name
const char* password = "123098123";       // Wi-Fi Password
const char* domainName = "www.bissongiot.com";

const byte DNS_PORT = 53;
IPAddress apIP(192, 168, 1, 1);

DNSServer dnsServer;
WebServer webServer(80);

// --- DHT22 Sensor Configuration ---
#define DHTPIN 18      // GPIO 18 connected to DHT22 Data pin
#define DHTTYPE DHT22  // DHT 22 (AM2302)
DHT dht(DHTPIN, DHTTYPE);

// HTML + JavaScript Webpage for Live Updates
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>DHT22 Weather Station</title>
  <style>
    body {
      font-family: Arial, Helvetica, sans-serif;
      margin: 0;
      padding: 20px;
      background-color: #ffffff;
      color: #111111;
      text-align: center;
    }
    .header {
      background-color: #2b2b2b;
      color: #ffffff;
      padding: 18px;
      font-size: 18px;
      font-weight: bold;
      max-width: 420px;
      margin: 0 auto 20px auto;
    }
    .card {
      border: 1px solid #cccccc;
      max-width: 360px;
      margin: 0 auto;
      padding: 35px 20px;
      box-sizing: border-box;
    }
    .label {
      font-size: 11px;
      color: #666666;
      letter-spacing: 0.8px;
      text-transform: uppercase;
      margin-bottom: 6px;
    }
    .value {
      font-size: 28px;
      font-weight: normal;
      margin-bottom: 35px;
    }
    .value:last-child {
      margin-bottom: 0;
    }
    .status {
      font-size: 12px;
      color: #888888;
      margin-top: 15px;
    }
  </style>
</head>
<body>
  <div class="header">DHT22 Weather Station</div>
  <div class="card">
    <div class="label">TEMPERATURE</div>
    <div class="value"><span id="temp">--</span> &deg;C</div>

    <div class="label">HUMIDITY</div>
    <div class="value"><span id="hum">--</span> %</div>

    <div class="label">HEAT INDEX</div>
    <div class="value"><span id="hic">--</span> &deg;C</div>
  </div>
  <div class="status" id="status">Reading sensor on GPIO 18...</div>

  <script>
    function updateSensorData() {
      fetch('/data')
        .then(response => response.json())
        .then(data => {
          if (data.error) {
            document.getElementById('status').innerText = 'Sensor read failed! Check GPIO 18 wiring.';
          } else {
            document.getElementById('temp').innerText = data.temperature.toFixed(2);
            document.getElementById('hum').innerText = data.humidity.toFixed(2);
            document.getElementById('hic').innerText = data.heatIndex.toFixed(2);
            document.getElementById('status').innerText = 'Live • Updated just now';
          }
        })
        .catch(err => {
          document.getElementById('status').innerText = 'Connection lost...';
        });
    }

    // Fetch immediately on load, then every 2.5 seconds
    updateSensorData();
    setInterval(updateSensorData, 2500);
  </script>
</body>
</html>
)rawliteral";

// Serve the main HTML page
void handleRoot() {
  webServer.send(200, "text/html", index_html);
}

// Serve live sensor readings as JSON
void handleSensorData() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor on GPIO 18!");
    webServer.send(200, "application/json", "{\"error\":true}");
    return;
  }

  float hic = dht.computeHeatIndex(t, h, false);

  String json = "{";
  json += "\"error\":false,";
  json += "\"temperature\":" + String(t, 2) + ",";
  json += "\"humidity\":" + String(h, 2) + ",";
  json += "\"heatIndex\":" + String(hic, 2);
  json += "}";

  webServer.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Configure Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ssid, password);

  // Start DNS Server for www.bissongiot.com
  dnsServer.setTTL(300);
  dnsServer.setErrorReplyCode(DNSReplyCode::ServerFailure);
  dnsServer.start(DNS_PORT, domainName, apIP);

  // Define Web Routes
  webServer.on("/", handleRoot);
  webServer.on("/data", handleSensorData);
  webServer.onNotFound(handleRoot);
  webServer.begin();

  Serial.println("Server started. Connect to Bissong-IoT-Station and visit http://bissongiot.com");
}

void loop() {
  dnsServer.processNextRequest();
  webServer.handleClient();
}
