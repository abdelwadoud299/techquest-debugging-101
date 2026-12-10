#include "TelemetryClient.h"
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
  WiFi.mode(WIFI_STA);
  WiFi.begin(_ssid, _pass);
  _lastWifiAttemptMs = millis();

  _clientId = "TechQuest-Team19-" + String((uint32_t)esp_random() % 9000 + 1000);
  _mqtt.setServer(_broker, _port);
  _mqtt.setSocketTimeout(2);
}

bool TelemetryClient::isWifiConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool TelemetryClient::isMqttConnected() {
  return _mqtt.connected();
}

void TelemetryClient::ensureWifi(unsigned long nowMs) {
  if (WiFi.status() == WL_CONNECTED) return;
  if (nowMs - _lastWifiAttemptMs < 10000) return;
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
  if (nowMs - _lastMqttAttemptMs < 5000) return;
  _lastMqttAttemptMs = nowMs;
  _mqtt.connect(_clientId.c_str());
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
    http.POST((uint8_t*)jsonPayload, strlen(jsonPayload));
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
  if (len == 0) return;

  _lastPublishMs = millis();

  if (_mqtt.connected()) {
    _mqtt.publish(_topic, payload);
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
