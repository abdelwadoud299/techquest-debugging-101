#include <Arduino.h>
#include <Wire.h>
#include "pins.h"

// Non-blocking loop intervals (ms)
constexpr unsigned long SENSOR_INTERVAL_MS  = 50;
constexpr unsigned long DISPLAY_INTERVAL_MS = 200;

unsigned long lastSensorMs  = 0;
unsigned long lastDisplayMs = 0;

void initHardware() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  pinMode(PIN_BTN_1, INPUT_PULLUP);
  pinMode(PIN_BTN_2, INPUT_PULLUP);
  pinMode(PIN_BTN_3, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
}

void updateSensors() {
  // TODO: Phase 2 - DebouncedButton, AnalogGuard, I2CWatchdog
}

void updateOutputs() {
  // TODO: Phase 2 - ServoLatch, BuzzerFeedback
}

void updateDisplay() {
  // TODO: Phase 2 - OledHMI, TelemetryClient
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n[Debugging 101 | Team %d] TechQuest ESP32 Booting...\n", TEAM_NUMBER);

  initHardware();
  Serial.println("[Debugging 101] Hardware initialized.");
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorMs >= SENSOR_INTERVAL_MS) {
    lastSensorMs = now;
    updateSensors();
    updateOutputs();
  }

  if (now - lastDisplayMs >= DISPLAY_INTERVAL_MS) {
    lastDisplayMs = now;
    updateDisplay();
  }
}
