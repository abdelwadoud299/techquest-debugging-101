#include <Arduino.h>
#include <Wire.h>
#include "pins.h"

// Non-blocking loop intervals (ms)
constexpr unsigned long SENSOR_INTERVAL_MS  = 100;
constexpr unsigned long DISPLAY_INTERVAL_MS = 250;

unsigned long lastSensorMs  = 0;
unsigned long lastDisplayMs = 0;

void initHardware() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  pinMode(PIN_BTN_1, INPUT_PULLUP);
  pinMode(PIN_BTN_2, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // TODO: Initialize selected sensors, OLED, Servo, Wi-Fi once competition theme is announced.
}

void updateSensors() {
  // TODO: Read sensors on SENSOR_INTERVAL_MS cadence
}

void updateOutputs() {
  // TODO: Update actuators / buzzer / relay / servo
}

void updateDisplay() {
  // TODO: Refresh OLED / Serial telemetry on DISPLAY_INTERVAL_MS cadence
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[Debugging 101] TechQuest ESP32 Booting...");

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
