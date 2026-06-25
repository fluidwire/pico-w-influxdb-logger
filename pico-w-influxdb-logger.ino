/*
 * Raspberry Pi Pico W -> InfluxDB Logger
 * --------------------------------------
 * Connects the $6 Pico W to WiFi and pushes sensor readings to an InfluxDB 2.x
 * bucket over HTTP using the line-protocol write API. This turns a tiny board
 * into a time-series data source you can graph in InfluxDB / Grafana with no
 * extra backend code.
 *
 * The demo logs the RP2040's on-chip temperature via analogReadTemp() so it
 * runs with zero wiring. Swap readSensors() for your real sensor.
 *
 * Required libraries (install via Library Manager):
 *   - "ArduinoHttpClient" by Arduino
 * Plus the board core (Boards Manager):
 *   - "Raspberry Pi Pico/RP2040" by Earle F. Philhower, III
 *     Then select board: "Raspberry Pi Pico W".
 *
 * Setup:
 *   1. Copy config.h.example to config.h
 *   2. Edit config.h with your WiFi creds + InfluxDB host/port/org/bucket/token
 *   3. Flash. Open Serial Monitor at 115200.
 *
 * InfluxDB 2.x write endpoint used:
 *   POST /api/v2/write?org=<org>&bucket=<bucket>&precision=s
 *   Header: Authorization: Token <token>
 *   Body:   line protocol, e.g.  pico_w,device=pico-w-demo temp_c=23.50
 * A 204 No Content response means the write succeeded.
 *
 * (c) 2026 Fluidwire. Released under the MIT License.
 * https://github.com/fluidwire
 */

#include <WiFi.h>
#include <ArduinoHttpClient.h>
#include "config.h"

const uint32_t SEND_INTERVAL_MS = 15000;

WiFiClient wifi;
HttpClient http = HttpClient(wifi, INFLUX_HOST, INFLUX_PORT);
uint32_t lastSend = 0;

void connectWiFi() {
  Serial.printf("WiFi: connecting to %s ", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf(" OK, ip=%s\n", WiFi.localIP().toString().c_str());
}

float readSensors() {
  // On-chip RP2040 temperature so the demo needs no wiring. Replace with your own.
  return analogReadTemp();   // deg C, provided by the Arduino-Pico core
}

void writeToInflux(float tempC) {
  // InfluxDB line protocol: <measurement>,<tag>=<value> <field>=<value>
  String body = String("pico_w,device=") + INFLUX_DEVICE +
                " temp_c=" + String(tempC, 2);

  String path = String("/api/v2/write?org=") + INFLUX_ORG +
                "&bucket=" + INFLUX_BUCKET + "&precision=s";

  http.beginRequest();
  http.post(path);
  http.sendHeader("Authorization", String("Token ") + INFLUX_TOKEN);
  http.sendHeader("Content-Type", "text/plain; charset=utf-8");
  http.sendHeader("Content-Length", body.length());
  http.beginBody();
  http.print(body);
  http.endRequest();

  int status = http.responseStatusCode();
  String resp = http.responseBody();   // drains the socket

  if (status == 204) {
    Serial.printf("Influx: wrote -> %s\n", body.c_str());
  } else {
    Serial.printf("Influx: write failed, HTTP %d: %s\n", status, resp.c_str());
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  connectWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();

  uint32_t now = millis();
  if (now - lastSend < SEND_INTERVAL_MS) return;
  lastSend = now;

  float tempC = readSensors();
  writeToInflux(tempC);
}
