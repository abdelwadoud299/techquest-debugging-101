#pragma once

// Team 19 Wi-Fi & Safe Config - Abdelwadoud & Eyad
// Tested on Giza-ITI lab network during Day 1 sprint
namespace VaultConfig {
  constexpr const char* WIFI_SSID = "Giza-ITI";
  constexpr const char* WIFI_PASS = "1T!00Net88#";

  // 4-digit PIN using buttons 1, 2, 3
  constexpr uint8_t PIN_LENGTH = 4;
  constexpr uint8_t SECRET_PIN[PIN_LENGTH] = {1, 2, 3, 1};
  constexpr bool    SHOW_PIN_ON_OLED = false; // Masked (* * _ _) per competition rubric

  // Security & Timing (ms)
  constexpr uint8_t       MAX_FAILED_ATTEMPTS = 3;
  constexpr unsigned long DEBOUNCE_MS         = 50;
  constexpr unsigned long DENIED_DISPLAY_MS   = 2000;
  constexpr unsigned long LOCKOUT_DURATION_MS = 30000; // Mandatory 30s TAMPER_ALARM lockout
  constexpr unsigned long ANALOG_TIMEOUT_MS   = 15000;
  constexpr unsigned long AUTO_RELOCK_MS      = 60000; // Long enough for USB power-cut test

  // Watchdog & Telemetry Cadence (ms)
  constexpr unsigned long I2C_POLL_MS         = 100;   // <= 500ms requirement
  constexpr unsigned long TELEMETRY_PERIOD_MS = 4000;  // 3-5s periodic push
  constexpr unsigned long WIFI_RETRY_MS       = 5000;
  constexpr unsigned long MQTT_RETRY_MS       = 3000;

  // Analog LDR Thresholds (12-bit ADC: 0..4095)
  // Wire-cut / short bounds from rulebook: < 10 or > 4085
  constexpr int ADC_FAULT_LOW      = 10;
  constexpr int ADC_FAULT_HIGH     = 4085;
  // Hysteresis band for environmental unlock (Room ~1400, Flash 100-400, Covered ~3000)
  // Cover LDR >= 2300 to unlock; uncover <= 1900 to reset.
  constexpr int LDR_HYST_HIGH      = 2300;
  constexpr int LDR_HYST_LOW       = 1900;

  // MPU-6050 physical shock/tamper threshold (> 1.85g per Surprise Challenge B)
  constexpr float MPU_SHOCK_G      = 1.85f;
}
