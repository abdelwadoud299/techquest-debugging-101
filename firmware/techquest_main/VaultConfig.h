#pragma once

// Team 19 Wi-Fi & Safe Configuration (Lab Wi-Fi: Giza-ITI)
namespace VaultConfig {
  constexpr const char* WIFI_SSID = "Giza-ITI";
  constexpr const char* WIFI_PASS = "1T!00Net88#";

  // 4-digit PIN using buttons 1, 2, 3
  constexpr uint8_t PIN_LENGTH = 4;
  constexpr uint8_t SECRET_PIN[PIN_LENGTH] = {1, 2, 3, 1};
  constexpr bool    SHOW_PIN_ON_OLED = true; // Set false before final demo for masked PIN

  // Security & Timing (ms)
  constexpr uint8_t       MAX_FAILED_ATTEMPTS = 3;
  constexpr unsigned long DEBOUNCE_MS         = 50;
  constexpr unsigned long DENIED_DISPLAY_MS   = 2000;
  constexpr unsigned long LOCKOUT_DURATION_MS = 15000;
  constexpr unsigned long ANALOG_TIMEOUT_MS   = 15000;
  constexpr unsigned long AUTO_RELOCK_MS      = 10000;

  // Watchdog & Telemetry Cadence (ms)
  constexpr unsigned long I2C_POLL_MS         = 100;   // <= 500ms requirement
  constexpr unsigned long TELEMETRY_PERIOD_MS = 4000;  // 3-5s periodic push
  constexpr unsigned long WIFI_RETRY_MS       = 5000;
  constexpr unsigned long MQTT_RETRY_MS       = 3000;

  // Analog LDR Thresholds (12-bit ADC: 0..4095)
  // Wire-cut / short bounds from rulebook: < 10 or > 4085
  constexpr int ADC_FAULT_LOW      = 10;
  constexpr int ADC_FAULT_HIGH     = 4085;
  // Hysteresis band for environmental unlock (e.g., shine light or cover LDR)
  // Default: ambient light >= 1400 unlocks; drops below 1100 resets.
  constexpr int LDR_HYST_HIGH      = 1400;
  constexpr int LDR_HYST_LOW       = 1100;

  // MPU-6050 physical shock/tamper threshold (m/s^2 delta from 1g)
  constexpr float MPU_TAMPER_DELTA = 12.0f;
}
