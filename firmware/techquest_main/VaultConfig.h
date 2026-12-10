#pragma once

// Team 19 Wi-Fi & Safe Configuration (Update WIFI_SSID / WIFI_PASS for venue Wi-Fi)
namespace VaultConfig {
  constexpr const char* WIFI_SSID = "YOUR_LAB_WIFI";
  constexpr const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

  // 4-digit PIN using buttons 1, 2, 3
  constexpr uint8_t PIN_LENGTH = 4;
  constexpr uint8_t SECRET_PIN[PIN_LENGTH] = {1, 2, 3, 1};

  // Security & Timing (ms)
  constexpr uint8_t       MAX_FAILED_ATTEMPTS = 3;
  constexpr unsigned long DEBOUNCE_MS         = 25;
  constexpr unsigned long DENIED_DISPLAY_MS   = 2000;
  constexpr unsigned long LOCKOUT_DURATION_MS = 15000;
  constexpr unsigned long ANALOG_TIMEOUT_MS   = 15000;
  constexpr unsigned long AUTO_RELOCK_MS      = 10000;

  // Watchdog & Telemetry Cadence (ms)
  constexpr unsigned long I2C_POLL_MS         = 100;   // <= 500ms requirement
  constexpr unsigned long TELEMETRY_PERIOD_MS = 3500;  // 3-5s periodic push

  // Analog LDR Thresholds (12-bit ADC: 0..4095)
  // Wire-cut / short bounds from rulebook: < 10 or > 4085
  constexpr int ADC_FAULT_LOW      = 10;
  constexpr int ADC_FAULT_HIGH     = 4085;
  // Hysteresis band for environmental unlock (e.g., shine light or cover LDR)
  // Default: ambient light >= 1400 unlocks; drops below 1100 resets.
  constexpr int LDR_HYST_HIGH      = 1400;
  constexpr int LDR_HYST_LOW       = 1100;

  // MPU-6050 physical shock/tamper threshold (m/s^2 delta from 1g)
  constexpr float MPU_TAMPER_DELTA = 6.0f;
}
