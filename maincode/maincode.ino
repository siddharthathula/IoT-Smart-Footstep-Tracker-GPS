#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <TinyGPS++.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

// --- CONFIGURATION ---
const char* ssid = "FootStep";
const char* password = "wordpass";

#define TRIG_PIN 5
#define ECHO_PIN 18
#define GPS_RX 16
#define GPS_TX 17

// --- OBJECTS ---
WebServer server(80);
TinyGPSPlus gps;
HardwareSerial SerialGPS(2);
Adafruit_MPU6050 mpu;
SemaphoreHandle_t dataMutex;

struct TelemetryData {
  double lat = 0.0, lng = 0.0;
  float speed = 0.0;
  int steps = 0, sats = 0;
  bool obstacle = false;
  String gpsStatus = "Searching";
  int obsThreshold = 45; 
} sharedData;

// --- HTML CONTENT ---
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><title>Telemetry Node</title>
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"/>
<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
<style>
  :root { --bg: #111214; --surface: #1c1e22; --text: #f0f0f0; --dim: #8e8e93; --accent: #4a90e2; --border: #2c2e33; --safe: #2ecc71; --alert: #e74c3c; }
  body { font-family: -apple-system, sans-serif; background: var(--bg); color: var(--text); margin: 0; padding: 0; height: 100vh; display: flex; flex-direction: column; overflow: hidden; }
  .top-bar { padding: 12px 15px; background: var(--bg); display: flex; justify-content: space-between; align-items: center; border-bottom: 1px solid var(--border); z-index: 1000; }
  h2 { font-size: 0.7rem; font-weight: 700; letter-spacing: 1.5px; margin: 0; text-transform: uppercase; color: var(--dim); }
  .map-container { flex: 1; position: relative; width: 100%; min-height: 200px; }
  #map { height: 100%; width: 100%; filter: invert(100%) hue-rotate(180deg) brightness(95%) contrast(90%); }
  .fab-center { position: absolute; bottom: 15px; right: 15px; width: 48px; height: 48px; background: var(--accent); border-radius: 50%; display: flex; align-items: center; justify-content: center; box-shadow: 0 4px 12px rgba(0,0,0,0.5); z-index: 1001; border: none; }
  .dashboard { background: var(--surface); padding: 15px 15px 25px; border-radius: 20px 20px 0 0; border-top: 1px solid var(--border); }
  .grid { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; margin-bottom: 15px; }
  .card { text-align: center; }
  .label { font-size: 0.5rem; color: var(--dim); text-transform: uppercase; }
  .value { font-size: 1rem; font-weight: 400; }
  .settings { border-top: 1px solid var(--border); padding-top: 12px; display: flex; flex-direction: column; gap: 10px; }
  .row { display: flex; justify-content: space-between; align-items: center; font-size: 0.7rem; }
  .btn-reset { background: transparent; color: var(--alert); border: 1px solid var(--alert); padding: 7px; border-radius: 6px; font-weight: 700; width: 100%; }
</style></head>
<body>
  <div class="top-bar"><h2>Tracker</h2><div id="stat-txt" style="font-size: 0.6rem; color: var(--dim); font-weight: 700;">CONNECTING</div></div>
  <div class="map-container"><div id="map"></div><button class="fab-center" onclick="centerMap()"><svg viewBox="0 0 24 24" width="22" fill="white"><path d="M12,8A4,4 0 0,1 16,12A4,4 0 0,1 12,16A4,4 0 0,1 8,12A4,4 0 0,1 12,8M3.05,13H1V11H3.05C3.5,6.83 6.83,3.5 11,3.05V1H13V3.05C17.17,3.5 20.5,6.83 20.95,11H23V13H20.95C20.5,17.17 17.17,20.5 13,20.95V23H11V20.95C6.83,20.5 3.5,17.17 3.05,13Z"/></svg></button></div>
  <div class="dashboard">
    <div class="grid">
      <div class="card"><div class="label">Steps</div><div class="value" id="steps">0</div></div>
      <div class="card"><div class="label">Speed</div><div class="value" id="speed">0.0</div></div>
      <div class="card"><div class="label">Prox</div><div id="obs" class="value" style="color:var(--safe)">OK</div></div>
      <div class="card"><div class="label">Sats</div><div class="value" id="sats">0</div></div>
    </div>
    <div class="settings">
      <div class="row"><span>Limit: <span id="obsVal">45</span>cm</span><input type="range" min="10" max="200" value="45" onchange="setObs(this.value)"></div>
      <button class="btn-reset" onclick="resetSteps()">RESET DATA</button>
    </div>
  </div>
<script>
  var map = L.map('map', {zoomControl: false, attributionControl: false}).setView([0,0], 19);
  L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png').addTo(map);
  var marker = L.circleMarker([0,0], {radius: 6, color: '#fff', fillColor: '#4a90e2', fillOpacity: 1, weight: 3}).addTo(map);
  var path = L.polyline([], {color: '#4a90e2', weight: 3, opacity: 0.4}).addTo(map);
  var lastPos = [0,0];
  function stream() {
    fetch('/data').then(r => r.json()).then(d => {
      document.getElementById('steps').innerText = d.steps;
      document.getElementById('speed').innerText = d.speed.toFixed(1);
      document.getElementById('sats').innerText = d.sats;
      const obs = document.getElementById('obs');
      obs.innerText = d.obs ? "ALERT" : "OK";
      obs.style.color = d.obs ? "var(--alert)" : "var(--safe)";
      document.getElementById('stat-txt').innerText = d.gps_status.toUpperCase();
      if(d.lat != 0 && d.lng != 0) {
        lastPos = [d.lat, d.lng];
        marker.setLatLng(lastPos);
        path.addLatLng(lastPos);
      }
    });
  }
  function centerMap() { if(lastPos[0] != 0) map.flyTo(lastPos, 19); }
  function resetSteps() { if(confirm("Reset counters?")) fetch('/reset'); }
  function setObs(val) { document.getElementById('obsVal').innerText = val; fetch('/setObs?val=' + val); }
  setInterval(stream, 1000);
</script></body></html>)rawliteral";

// --- TASKS ---
void sensorTask(void *pvParameters) {
  float oldMag = 0; unsigned long lastStep = 0;
  for(;;) {
    // 1. Process GPS
    while (SerialGPS.available() > 0) gps.encode(SerialGPS.read());
    
    // 2. Process IMU for Step Counting
    sensors_event_t a, g, t;
    if (mpu.getEvent(&a, &g, &t)) {
      float mag = sqrt(sq(a.acceleration.x) + sq(a.acceleration.y) + sq(a.acceleration.z));
      float filtered = (mag * 0.7) + (oldMag * 0.3);
      oldMag = filtered;
      if (filtered > 15.2 && (millis() - lastStep > 350)) { 
        if (xSemaphoreTake(dataMutex, portMAX_DELAY)) {
            sharedData.steps++; 
            xSemaphoreGive(dataMutex);
        }
        lastStep = millis(); 
      }
    }

    // 3. Process Distance Sensor
    digitalWrite(TRIG_PIN, LOW); delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    long dur = pulseIn(ECHO_PIN, HIGH, 25000);
    float dist = (dur * 0.034) / 2;

    // 4. Update Shared State
    if (xSemaphoreTake(dataMutex, portMAX_DELAY)) {
      if (gps.location.isUpdated()) {
        sharedData.lat = gps.location.lat(); 
        sharedData.lng = gps.location.lng();
        sharedData.speed = gps.speed.kmph(); 
        sharedData.sats = gps.satellites.value();
      }
      sharedData.gpsStatus = (!gps.location.isValid() || gps.satellites.value() < 3) ? "Searching" : (gps.location.age() > 3000 ? "Stale" : "Fixed");
      sharedData.obstacle = (dist > 1 && dist < sharedData.obsThreshold);
      xSemaphoreGive(dataMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void setup() {
  Serial.begin(115200);
  SerialGPS.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  Wire.begin(21, 22);
  
  pinMode(TRIG_PIN, OUTPUT); 
  pinMode(ECHO_PIN, INPUT);

  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
  }

  // --- WIFI CONNECTION ---
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nCONNECTED!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("tracker")) { 
    Serial.println("mDNS started: http://tracker.local");
    MDNS.addService("http", "tcp", 80); 
  }

  dataMutex = xSemaphoreCreateMutex();

  // --- SERVER ROUTES ---
  server.on("/", []() { server.send(200, "text/html", index_html); });
  
  server.on("/data", []() {
    String j = "";
    if (xSemaphoreTake(dataMutex, portMAX_DELAY)) {
      j = "{\"lat\":" + String(sharedData.lat, 6) + ",\"lng\":" + String(sharedData.lng, 6) + 
          ",\"speed\":" + String(sharedData.speed, 1) + ",\"steps\":" + String(sharedData.steps) + 
          ",\"sats\":" + String(sharedData.sats) + ",\"obs\":" + (sharedData.obstacle ? "true" : "false") + 
          ",\"gps_status\":\"" + sharedData.gpsStatus + "\"}";
      xSemaphoreGive(dataMutex);
    }
    server.send(200, "application/json", j);
  });

  server.on("/reset", []() {
    if (xSemaphoreTake(dataMutex, portMAX_DELAY)) { sharedData.steps = 0; xSemaphoreGive(dataMutex); }
    server.send(200, "text/plain", "OK");
  });

  server.on("/setObs", []() {
    if (server.hasArg("val")) {
      if (xSemaphoreTake(dataMutex, portMAX_DELAY)) { sharedData.obsThreshold = server.arg("val").toInt(); xSemaphoreGive(dataMutex); }
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();

  // Create sensor task on Core 0 (Radio Core) to keep Core 1 free for the WebServer
  xTaskCreatePinnedToCore(sensorTask, "Sensors", 8192, NULL, 1, NULL, 0);
}

void loop() { 
  server.handleClient(); 
  vTaskDelay(pdMS_TO_TICKS(5)); 
}
