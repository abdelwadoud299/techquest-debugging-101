#include "VaultStorage.h"

void VaultStorage::begin() {
  _prefs.begin(NVS_NS, false);
}

void VaultStorage::saveState(uint8_t stateCode, uint8_t failedAttempts, bool tamperAlert) {
  _prefs.putUChar("state", stateCode);
  _prefs.putUChar("fails", failedAttempts);
  _prefs.putBool("tamper", tamperAlert);
}

void VaultStorage::loadState(uint8_t& stateCode, uint8_t& failedAttempts, bool& tamperAlert) {
  stateCode      = _prefs.getUChar("state", 0);
  failedAttempts = _prefs.getUChar("fails", 0);
  tamperAlert    = _prefs.getBool("tamper", false);
}
