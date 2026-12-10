#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

class TelemetryClient {
public:
  TelemetryClient(const char* ssid,
                  const char* pass,
                  const char* mqttBroker,
                  int mqttPort,
                  const char* mqttTopic,
                  const char* httpFallbackUrl,
                  unsigned long periodMs);

  void begin();
  void update(unsigned long nowMs,
              const char* safeState,
              bool tamperAlert,
              uint8_t failedAttempts,
              int ambientValue,
              int servoAngle);

  void publishNow(const char* safeState,
                  bool tamperAlert,
                  uint8_t failedAttempts,
                  int ambientValue,
                  int servoAngle);

  bool isWifiConnected() const;
  bool isMqttConnected();

private:
  void ensureWifi(unsigned long nowMs);
  void ensureMqtt(unsigned long nowMs);
  void sendHttpFallback(const char* jsonPayload);

  const char* _ssid;
  const char* _pass;
  const char* _broker;
  int _port;
  const char* _topic;
  const char* _httpUrl;
  unsigned long _periodMs;

  WiFiClient _wifiClient;
  PubSubClient _mqtt;
  String _clientId;

  unsigned long _lastWifiAttemptMs;
  unsigned long _lastMqttAttemptMs;
  unsigned long _lastPublishMs;
};
