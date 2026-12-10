#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class OledHMI {
public:
  OledHMI(uint8_t addr, int width = 128, int height = 64);
  void begin();
  void render(bool busOk,
              const char* stateLabel,
              const uint8_t* enteredPin,
              uint8_t enteredDigits,
              uint8_t pinLength,
              bool showPin,
              int ldrValue,
              uint8_t failedAttempts,
              bool mqttConnected,
              bool wifiConnected);

private:
  uint8_t _addr;
  Adafruit_SSD1306 _display;
  bool _initialized;
  bool _wasDisconnected;
};
