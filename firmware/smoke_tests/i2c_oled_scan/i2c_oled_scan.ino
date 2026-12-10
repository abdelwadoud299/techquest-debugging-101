#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr int OLED_WIDTH  = 128;
constexpr int OLED_HEIGHT = 64;
constexpr int OLED_ADDR   = 0x3C;

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

void scanI2C() {
  Serial.println("Scanning I2C bus (SDA=21, SCL=22)...");
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Found I2C device at 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) {
    Serial.println("  No I2C devices found. Check SDA/SCL and 3.3V/GND.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Debugging 101: ESP32 Smoke Test ===");

  Wire.begin(21, 22);
  scanI2C();

  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("Debugging 101");
    display.println("TechQuest 2026");
    display.println("ESP32 Smoke Test OK");
    display.display();
    Serial.println("OLED initialized at 0x3C.");
  } else {
    Serial.println("OLED not detected at 0x3C (skipping display test).");
  }
}

void loop() {
  delay(2000);
}
