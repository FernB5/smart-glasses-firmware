// SmartGlassesCam
// ESP32-S3 firmware for the AI Smart Glasses senior design project.
// Serves the camera (live MJPEG + still capture) and the obstacle
// sensor over HTTP for the Android app, and drives the haptic
// motor when something gets too close.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_wifi.h"

#include "config.h"
#include "credentials.h"   // local Wi-Fi settings, not in git
#include "camera.h"
#include "sensors.h"

WebServer server(80);

// ------------- MJPEG stream constants --------------------
#define PART_BOUNDARY "123456789000000000000987654321"

static const char* STREAM_CONTENT_TYPE =
    "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;

static const char* STREAM_BOUNDARY =
    "\r\n--" PART_BOUNDARY "\r\n";

static const char* STREAM_PART =
    "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

// =========================================================
//                     HTTP HANDLERS
// =========================================================

// Live preview for the app, multipart MJPEG at low resolution
void handle_stream() {
  set_stream_mode();

  WiFiClient client = server.client();

  server.sendContent("HTTP/1.1 200 OK\r\n");
  server.sendContent("Content-Type: ");
  server.sendContent(STREAM_CONTENT_TYPE);
  server.sendContent("\r\n");
  server.sendContent("Access-Control-Allow-Origin: *\r\n");
  server.sendContent("\r\n");

  while (client.connected()) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      break;
    }

    server.sendContent(STREAM_BOUNDARY);

    char header[64];
    snprintf(header, sizeof(header), STREAM_PART, fb->len);
    server.sendContent(header);

    client.write(fb->buf, fb->len);
    esp_camera_fb_return(fb);

    // This loop doesn't return to loop() until the app disconnects,
    // so keep the obstacle sensor and haptics running from here.
    update_tof_and_haptics();

    delay(STREAM_FRAME_DELAY_MS);
  }
}

// Single full-resolution JPEG, used as the prompt image for Gemini
void handle_capture() {
  set_capture_mode();

  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Camera capture failed");
    return;
  }

  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "0");
  server.send_P(200, "image/jpeg",
                reinterpret_cast<const char*>(fb->buf),
                fb->len);
  esp_camera_fb_return(fb);
}

void handle_root() {
  String text;
  text  = "SmartGlassesCam\r\n\r\nEndpoints:\r\n";
  text += "/capture  - single JPEG\r\n";
  text += "/stream   - multipart MJPEG\r\n";
  text += "/net      - mode & IP\r\n";
  text += "/tof      - current distance JSON\r\n";
  server.send(200, "text/plain", text);
}

void handle_net() {
  bool sta = (WiFi.getMode() & WIFI_MODE_STA) && (WiFi.status() == WL_CONNECTED);
  IPAddress ip = sta ? WiFi.localIP() : WiFi.softAPIP();
  String text = String("Mode: ") + (sta ? "STA" : "AP") + "\nIP: " + ip.toString();
  server.send(200, "text/plain", text);
}

void handle_tof() {
  if (!tof_ok) {
    server.send(500, "application/json",
                "{\"error\":\"tof_not_initialized\"}");
    return;
  }

  char buf[96];
  snprintf(buf, sizeof(buf),
           "{\"distance_mm\":%d,\"obstacle\":%s}",
           (int)last_distance_mm,
           obstacle_now ? "true" : "false");
  server.send(200, "application/json", buf);
}

// =========================================================
//                         WI-FI
// =========================================================

// Prefer the home/hotspot network, fall back to our own AP
void start_wifi() {
  Serial.println("Connecting to Wi-Fi (STA)...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(STA_SSID, STA_PASS);

  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("STA connected. ESP IP: ");
    Serial.println(WiFi.localIP());
    // power saving, helps with heat inside the frame
    WiFi.setSleep(true);
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    esp_wifi_set_max_tx_power(WIFI_TX_POWER);
  } else {
    Serial.println("STA connect failed, starting fallback AP.");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("AP SSID: "); Serial.println(AP_SSID);
    Serial.print("AP IP:   "); Serial.println(WiFi.softAPIP());
  }
}

// =========================================================
//                       SETUP / LOOP
// =========================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nStarting SmartGlassesCam...");

  if (!psramFound()) {
    Serial.println("WARNING: PSRAM not found. Enable OPI PSRAM in Tools menu!");
  }

  if (!init_camera()) {
    Serial.println("Fatal: camera init failed");
    while (true) delay(1000);
  }
  Serial.println("Camera init OK");

  init_tof_and_haptics();
  start_wifi();

  server.on("/", handle_root);
  server.on("/net", HTTP_GET, handle_net);
  server.on("/capture", HTTP_GET, handle_capture);
  server.on("/stream", HTTP_GET, handle_stream);
  server.on("/tof", HTTP_GET, handle_tof);
  server.begin();

  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
  update_tof_and_haptics();
}
