#pragma once
#include <Arduino.h>
#include "DebouncedButton.h"
#include "AnalogGuard.h"
#include "I2CWatchdog.h"
#include "ServoLatch.h"
#include "BuzzerFeedback.h"
#include "TelemetryClient.h"
#include "VaultStorage.h"

class VaultFSM {
public:
  enum class State : uint8_t {
    LOCKED = 0,
    KEY_ENTRY = 1,
    ANALOG_REQ = 2,
    UNLOCKED = 3,
    ACCESS_DENIED = 4,
    TAMPER_ALARM = 5
  };

  VaultFSM(DebouncedButton* buttons[3],
           AnalogGuard& analog,
           I2CWatchdog& watchdog,
           ServoLatch& servo,
           BuzzerFeedback& buzzer,
           TelemetryClient& telemetry,
           VaultStorage& storage);

  void begin();
  void update(unsigned long nowMs);

  const char* stateName() const;
  State currentState() const { return _state; }
  uint8_t enteredCount() const { return _pinIndex; }
  const uint8_t* enteredDigits() const { return _enteredPin; }
  uint8_t failedAttempts() const { return _failedAttempts; }
  bool isTamperActive() const { return _state == State::TAMPER_ALARM; }

private:
  void transitionTo(State next, unsigned long nowMs);
  void handleKeyInput(uint8_t digit, unsigned long nowMs);
  void checkPin();
  void pushTelemetry();

  DebouncedButton* _buttons[3];
  AnalogGuard& _analog;
  I2CWatchdog& _watchdog;
  ServoLatch& _servo;
  BuzzerFeedback& _buzzer;
  TelemetryClient& _telemetry;
  VaultStorage& _storage;

  State _state;
  unsigned long _stateEnteredMs;
  uint8_t _enteredPin[4];
  uint8_t _pinIndex;
  uint8_t _failedAttempts;
  bool _inLockout;
};
