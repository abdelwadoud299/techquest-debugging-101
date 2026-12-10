#include "OledHMI.h"

OledHMI::OledHMI(uint8_t addr, int width, int height)
  : _addr(addr),
    _display(width, height, &Wire, -1),
    _initialized(false),
    _wasDisconnected(false) {}

void OledHMI::begin() {
  if (_display.begin(SSD1306_SWITCHCAPVCC, _addr)) {
    _initialized = true;
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _display.setCursor(0, 0);
    _display.println("Debugging 101 | T-19");
    _display.println("Booting Safe FSM...");
    _display.display();
  }
}

void OledHMI::render(bool busOk,
                     const char* stateLabel,
                     const uint8_t* enteredPin,
                     uint8_t enteredDigits,
                     uint8_t pinLength,
                     bool showPin,
                     int ldrValue,
                     uint8_t failedAttempts,
                     bool mqttConnected,
                     bool wifiConnected) {
  if (!busOk) {
    _wasDisconnected = true;
    return;
  }

  // Re-init OLED automatically if it was hot-reconnected after a wire-cut test
  if (_wasDisconnected || !_initialized) {
    _wasDisconnected = false;
    if (_display.begin(SSD1306_SWITCHCAPVCC, _addr)) {
      _initialized = true;
    } else {
      return;
    }
  }

  _display.clearDisplay();
  _display.setTextSize(1);
  _display.setTextColor(SSD1306_WHITE);

  // Header
  _display.setCursor(0, 0);
  _display.print("TEAM 19 | ");
  if (mqttConnected) {
    _display.println("MQTT:OK");
  } else if (wifiConnected) {
    _display.println("HTTP:OK");
  } else {
    _display.println("OFFLINE");
  }
  _display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // State
  _display.setCursor(0, 15);
  _display.print("STATE: ");
  _display.println(stateLabel);

  // PIN progress or contextual prompt
  _display.setCursor(0, 29);
  if (strcmp(stateLabel, "ANALOG_REQ") == 0) {
    _display.println("STEP2: COVER LDR!");
  } else {
    _display.print("PIN  : ");
    for (uint8_t i = 0; i < pinLength; i++) {
      if (i < enteredDigits) {
        if (showPin && enteredPin != nullptr) {
          _display.printf("%d ", enteredPin[i]);
        } else {
          _display.print("* ");
        }
      } else {
        _display.print("_ ");
      }
    }
    _display.println();
  }

  // Telemetry values
  _display.setCursor(0, 43);
  _display.printf("LDR:%4d  FAIL:%d/3", ldrValue, failedAttempts);

  _display.setCursor(0, 55);
  _display.print("BTN1..3 | I2C:OK");

  _display.display();
}
