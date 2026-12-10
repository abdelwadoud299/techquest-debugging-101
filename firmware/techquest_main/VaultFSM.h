#pragma once
#include <Arduino.h>
#include "DebouncedButton.h"
#include "AnalogGuard.h"
#include "I2CWatchdog.h"
#include "ServoLatch.h"
#include "BuzzerFeedback.h"
#include "TelemetryClient.h"

class VaultFSM {
public:
  enum class State {
    LOCKED,
    KEY_ENTRY,
    ANALOG_REQ,
    UNLOCKED,
    ACCESS_DENIED,
    TAMPER_ALARM
  };

  VaultFSM(DebouncedButton* buttons[3],
           AnalogGuard& analog,
           I2CWatchdog& watchdog,
           ServoLatch& servo,
           BuzzerFeedback& buzzer,
           TelemetryClient& telemetry);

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

  State _state;
  unsigned long _stateEnteredMs;
  uint8_t _enteredPin[4];
  uint8_t _pinIndex;
  uint8_t _failedAttempts;
  bool _inLockout;
  unsigned long _resetHoldStartMs;
};
