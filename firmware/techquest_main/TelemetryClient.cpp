#include "TelemetryClient.h"
#include "VaultConfig.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

TelemetryClient::TelemetryClient(const char* ssid,
                                 const char* pass,
                                 const char* mqttBroker,
                                 int mqttPort,
                                 const char* mqttTopic,
                                 const char* httpFallbackUrl,
                                 unsigned long periodMs)
  : _ssid(ssid),
    _pass(pass),
    _broker(mqttBroker),
    _port(mqttPort),
    _topic(mqttTopic),
    _httpUrl(httpFallbackUrl),
    _periodMs(periodMs),
    _mqtt(_wifiClient),
    _lastWifiAttemptMs(0),
    _lastMqttAttemptMs(0),
    _lastPublishMs(0) {}

void TelemetryClient::begin() {
  // Eyad: using eFuse MAC for the MQTT client ID so we never collide on broker.hivemq.com,
  // plus HTTPS POST fallback to Railway in case lab Wi-Fi blocks port 1883.
  WiFi.mode(WIFI_STA);
  WiFi.begin(_ssid, _pass);
  _lastWifiAttemptMs = millis();

  uint64_t mac = ESP.getEfuseMac();
  char cid[40];
  snprintf(cid, sizeof(cid), "TechQuest-T19-%04X%08X",
           (uint16_t)(mac >> 32), (uint32_t)mac);
  _clientId = cid;

  _mqtt.setServer(_broker, _port);
  _mqtt.setBufferSize(512);
  _mqtt.setKeepAlive(15);
  _mqtt.setSocketTimeout(10);
}

bool TelemetryClient::isWifiConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool TelemetryClient::isMqttConnected() {
  return _mqtt.connected();
}

void TelemetryClient::ensureWifi(unsigned long nowMs) {
  if (WiFi.status() == WL_CONNECTED) return;
  if (nowMs - _lastWifiAttemptMs < VaultConfig::WIFI_RETRY_MS) return;
  _lastWifiAttemptMs = nowMs;
  WiFi.disconnect();
  WiFi.begin(_ssid, _pass);
}

void TelemetryClient::ensureMqtt(unsigned long nowMs) {
  if (WiFi.status() != WL_CONNECTED) return;
  if (_mqtt.connected()) {
    _mqtt.loop();
    return;
  }
  if (nowMs - _lastMqttAttemptMs < VaultConfig::MQTT_RETRY_MS) return;
  _lastMqttAttemptMs = nowMs;

  static const char* lwt =
    "{\"safe_state\":\"OFFLINE\",\"tamper_alert\":false,"
    "\"failed_attempts\":0,\"ambient_sensor_value\":0,\"servo_angle\":0}";

  if (_mqtt.connect(_clientId.c_str(), nullptr, nullptr, _topic, 1, false, lwt)) {
    Serial.printf("[MQTT] Connected as %s\n", _clientId.c_str());
    _lastPublishMs = 0;  // Force immediate status push on next tick
  } else {
    Serial.printf("[MQTT] Connect failed rc=%d\n", _mqtt.state());
  }
}

void TelemetryClient::sendHttpFallback(const char* jsonPayload) {
  if (WiFi.status() != WL_CONNECTED || _httpUrl == nullptr) return;
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(2);

  HTTPClient http;
  if (http.begin(client, _httpUrl)) {
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(2000);
    int code = http.POST((uint8_t*)jsonPayload, strlen(jsonPayload));
    Serial.printf("[HTTP] POST -> %d\n", code);
    http.end();
  }
}

void TelemetryClient::publishNow(const char* safeState,
                                 bool tamperAlert,
                                 uint8_t failedAttempts,
                                 int ambientValue,
                                 int servoAngle) {
  JsonDocument doc;
  doc["safe_state"] = safeState;
  doc["tamper_alert"] = tamperAlert;
  doc["failed_attempts"] = failedAttempts;
  doc["ambient_sensor_value"] = ambientValue;
  doc["servo_angle"] = servoAngle;

  char payload[256];
  size_t len = serializeJson(doc, payload, sizeof(payload));
  if (len == 0 || len >= sizeof(payload)) return;

  _lastPublishMs = millis();

  if (_mqtt.connected()) {
    if (_mqtt.publish(_topic, payload)) {
      Serial.printf("[MQTT] -> %s\n", payload);
    }
  } else if (WiFi.status() == WL_CONNECTED) {
    sendHttpFallback(payload);
  }
}

void TelemetryClient::update(unsigned long nowMs,
                             const char* safeState,
                             bool tamperAlert,
                             uint8_t failedAttempts,
                             int ambientValue,
                             int servoAngle) {
  ensureWifi(nowMs);
  ensureMqtt(nowMs);

  if (nowMs - _lastPublishMs >= _periodMs) {
    publishNow(safeState, tamperAlert, failedAttempts, ambientValue, servoAngle);
  }
}
