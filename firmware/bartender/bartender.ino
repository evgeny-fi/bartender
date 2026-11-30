// Pourhouse ESP32-S3 pilot controller.
// Outputs default OFF. All pump commands are time limited; hold commands require a heartbeat.
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "config.h"

constexpr uint8_t CHANNEL_COUNT = 4;
constexpr uint32_t PWM_HZ = 20000;
constexpr uint8_t PWM_BITS = 8;
constexpr uint8_t PWM_FULL = 255;
constexpr uint32_t MAX_TIMED_RUN_MS = 120000;
constexpr uint32_t HOLD_HEARTBEAT_TIMEOUT_MS = 1000;
constexpr uint32_t HOLD_MAX_MS = 30000;
constexpr uint32_t SERVICE_WATCHDOG_MS = 250;

const uint8_t pumpPins[CHANNEL_COUNT] = {
  POURHOUSE_PUMP1_GPIO, POURHOUSE_PUMP2_GPIO,
  POURHOUSE_PUMP3_GPIO, POURHOUSE_PUMP4_GPIO
};

WebServer server(80);
Preferences preferences;
enum class RunMode : uint8_t { Idle, Timed, Hold };
RunMode runMode = RunMode::Idle;
int8_t activeChannel = -1;
uint32_t stopAt = 0;
uint32_t holdStartedAt = 0;
uint32_t lastHeartbeatAt = 0;
float flowMlPerSecond[CHANNEL_COUNT] = {0, 0, 0, 0};
bool outputsReady = false;

bool timeReached(uint32_t now, uint32_t deadline) {
  return static_cast<int32_t>(now - deadline) >= 0;
}

void outputsOff() {
  for (uint8_t i = 0; i < CHANNEL_COUNT; ++i) ledcWrite(pumpPins[i], 0);
  activeChannel = -1;
  runMode = RunMode::Idle;
  stopAt = 0;
}

void sendJson(int statusCode, const String &body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(statusCode, "application/json; charset=utf-8", body);
}

bool parseChannel(uint8_t &channel) {
  if (!server.hasArg("channel")) return false;
  int parsed = server.arg("channel").toInt();
  if (parsed < 1 || parsed > CHANNEL_COUNT) return false;
  channel = static_cast<uint8_t>(parsed - 1);
  return true;
}

void startOutput(uint8_t channel, RunMode mode, uint32_t durationMs = 0) {
  outputsOff();
  ledcWrite(pumpPins[channel], PWM_FULL);
  activeChannel = channel;
  runMode = mode;
  if (mode == RunMode::Timed) stopAt = millis() + durationMs;
  if (mode == RunMode::Hold) {
    holdStartedAt = millis();
    lastHeartbeatAt = holdStartedAt;
    stopAt = holdStartedAt + HOLD_MAX_MS;
  }
}

String statusJson() {
  String json = "{\"ready\":" + String(outputsReady ? "true" : "false") +
    ",\"mode\":\"" + String(runMode == RunMode::Timed ? "timed" : runMode == RunMode::Hold ? "hold" : "idle") +
    "\",\"activeChannel\":" + String(activeChannel < 0 ? 0 : activeChannel + 1) +
    ",\"remainingMs\":";
  uint32_t remaining = (runMode == RunMode::Timed || runMode == RunMode::Hold) && !timeReached(millis(), stopAt) ? stopAt - millis() : 0;
  json += String(remaining) + ",\"flowMlPerSecond\":[";
  for (uint8_t i = 0; i < CHANNEL_COUNT; ++i) {
    if (i) json += ",";
    json += String(flowMlPerSecond[i], 3);
  }
  json += "]}";
  return json;
}

void handleStart() {
  uint8_t channel;
  if (!outputsReady) return sendJson(503, "{\"ok\":false,\"error\":\"outputs_not_ready\"}");
  if (!parseChannel(channel) || !server.hasArg("ms")) return sendJson(400, "{\"ok\":false,\"error\":\"channel_and_ms_required\"}");
  uint32_t durationMs = static_cast<uint32_t>(server.arg("ms").toInt());
  if (durationMs < 250 || durationMs > MAX_TIMED_RUN_MS) return sendJson(400, "{\"ok\":false,\"error\":\"duration_out_of_range\"}");
  if (runMode != RunMode::Idle) return sendJson(409, "{\"ok\":false,\"error\":\"another_output_is_active\"}");
  startOutput(channel, RunMode::Timed, durationMs);
  sendJson(200, "{\"ok\":true,\"channel\":" + String(channel + 1) + ",\"durationMs\":" + String(durationMs) + "}");
}

void handleHold() {
  uint8_t channel;
  if (!outputsReady) return sendJson(503, "{\"ok\":false,\"error\":\"outputs_not_ready\"}");
  if (!parseChannel(channel)) return sendJson(400, "{\"ok\":false,\"error\":\"channel_required\"}");
  if (runMode != RunMode::Idle) return sendJson(409, "{\"ok\":false,\"error\":\"another_output_is_active\"}");
  startOutput(channel, RunMode::Hold);
  sendJson(200, "{\"ok\":true,\"channel\":" + String(channel + 1) + ",\"watchdogMs\":" + String(HOLD_HEARTBEAT_TIMEOUT_MS) + "}");
}

void handleHeartbeat() {
  uint8_t channel;
  if (runMode != RunMode::Hold || !parseChannel(channel) || channel != activeChannel) {
    return sendJson(409, "{\"ok\":false,\"error\":\"no_matching_hold\"}");
  }
  lastHeartbeatAt = millis();
  sendJson(200, "{\"ok\":true}");
}

void handleStop() {
  outputsOff();
  sendJson(200, "{\"ok\":true,\"activeChannel\":0}");
}

void handleSaveCalibration() {
  uint8_t channel;
  if (!parseChannel(channel) || !server.hasArg("seconds") || !server.hasArg("ml")) {
    return sendJson(400, "{\"ok\":false,\"error\":\"channel_seconds_and_ml_required\"}");
  }
  float seconds = server.arg("seconds").toFloat();
  float ml = server.arg("ml").toFloat();
  if (seconds <= 0 || seconds > 120 || ml <= 0 || ml > 5000) return sendJson(400, "{\"ok\":false,\"error\":\"measurement_out_of_range\"}");
  flowMlPerSecond[channel] = ml / seconds;
  char key[5];
  snprintf(key, sizeof(key), "p%u", channel + 1);
  preferences.putFloat(key, flowMlPerSecond[channel]);
  sendJson(200, "{\"ok\":true,\"flowMlPerSecond\":" + String(flowMlPerSecond[channel], 3) + "}");
}

void serveFile(const char *path, const char *contentType) {
  File file = LittleFS.open(path, "r");
  if (!file) return server.send(404, "text/plain; charset=utf-8", "Asset not found");
  server.sendHeader("Cache-Control", "public, max-age=3600");
  server.streamFile(file, contentType);
  file.close();
}

void setupRoutes() {
  server.on("/api/status", HTTP_GET, []() { sendJson(200, statusJson()); });
  server.on("/api/start", HTTP_POST, handleStart);
  server.on("/api/hold", HTTP_POST, handleHold);
  server.on("/api/heartbeat", HTTP_POST, handleHeartbeat);
  server.on("/api/stop", HTTP_POST, handleStop);
  server.on("/api/calibration", HTTP_POST, handleSaveCalibration);
  server.on("/", HTTP_GET, []() { serveFile("/index.html", "text/html; charset=utf-8"); });
  server.on("/assets/ingredient-icon-tiles.png", HTTP_GET, []() { serveFile("/assets/ingredient-icon-tiles.png", "image/png"); });
  server.on("/assets/ingredient-icon-addons.png", HTTP_GET, []() { serveFile("/assets/ingredient-icon-addons.png", "image/png"); });
  server.onNotFound([]() { server.send(404, "text/plain; charset=utf-8", "Not found"); });
}

void setup() {
  Serial.begin(115200);
  delay(150);
  outputsReady = true;
  for (uint8_t i = 0; i < CHANNEL_COUNT; ++i) {
    pinMode(pumpPins[i], OUTPUT);
    digitalWrite(pumpPins[i], LOW);
    if (!ledcAttach(pumpPins[i], PWM_HZ, PWM_BITS)) {
      outputsReady = false;
      Serial.printf("PWM setup failed on GPIO %u\n", pumpPins[i]);
    }
  }
  outputsOff();

  preferences.begin("pourhouse", false);
  for (uint8_t i = 0; i < CHANNEL_COUNT; ++i) {
    char key[5];
    snprintf(key, sizeof(key), "p%u", i + 1);
    flowMlPerSecond[i] = preferences.getFloat(key, 0.0f);
  }

  if (!LittleFS.begin(false, "/littlefs", 10, "littlefs")) {
    Serial.println("LittleFS mount failed; web interface unavailable.");
  }
  WiFi.mode(WIFI_AP);
  bool apStarted = WiFi.softAP(POURHOUSE_WIFI_SSID, POURHOUSE_WIFI_PASSWORD, 1, 0, 4);
  Serial.printf("Access point %s · %s · IP %s\n", POURHOUSE_WIFI_SSID, apStarted ? "ready" : "failed", WiFi.softAPIP().toString().c_str());
  setupRoutes();
  server.begin();
  Serial.println("Pourhouse ready. Outputs OFF. Connect the iPad Wi-Fi and open http://192.168.4.1");
}

void loop() {
  server.handleClient();
  uint32_t now = millis();
  if (runMode == RunMode::Timed && timeReached(now, stopAt)) outputsOff();
  if (runMode == RunMode::Hold && (now - lastHeartbeatAt >= HOLD_HEARTBEAT_TIMEOUT_MS || timeReached(now, stopAt))) outputsOff();
  delay(1);
}
