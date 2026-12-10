#pragma once
#include <Arduino.h>
#include <Preferences.h>

class VaultStorage {
public:
  void begin();
  void saveState(uint8_t stateCode, uint8_t failedAttempts, bool tamperAlert);
  void loadState(uint8_t& stateCode, uint8_t& failedAttempts, bool& tamperAlert);

private:
  Preferences _prefs;
  static constexpr const char* NVS_NS = "team19-safe";
};
