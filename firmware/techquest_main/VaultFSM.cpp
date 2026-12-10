#include "VaultFSM.h"
#include "VaultConfig.h"

VaultFSM::VaultFSM(DebouncedButton* buttons[3],
                   AnalogGuard& analog,
                   I2CWatchdog& watchdog,
                   ServoLatch& servo,
                   BuzzerFeedback& buzzer,
                   TelemetryClient& telemetry)
  : _analog(analog),
    _watchdog(watchdog),
    _servo(servo),
    _buzzer(buzzer),
    _telemetry(telemetry),
    _state(State::LOCKED),
    _stateEnteredMs(0),
    _pinIndex(0),
    _failedAttempts(0),
    _inLockout(false),
    _resetHoldStartMs(0) {
  for (int i = 0; i < 3; i++) {
    _buttons[i] = buttons[i];
  }
  memset(_enteredPin, 0, sizeof(_enteredPin));
}

void VaultFSM::begin() {
  _state = State::LOCKED;
  _stateEnteredMs = millis();
  _servo.lockImmediate();
}

const char* VaultFSM::stateName() const {
  switch (_state) {
    case State::LOCKED:        return "LOCKED";
    case State::KEY_ENTRY:     return "KEY_ENTRY";
    case State::ANALOG_REQ:    return "ANALOG_REQ";
    case State::UNLOCKED:      return "UNLOCKED";
    case State::ACCESS_DENIED: return "ACCESS_DENIED";
    case State::TAMPER_ALARM:  return "TAMPER_ALARM";
    default:                   return "LOCKED";
  }
}

void VaultFSM::pushTelemetry() {
  _telemetry.publishNow(stateName(),
                        isTamperActive(),
                        _failedAttempts,
                        _analog.rawValue(),
                        _servo.currentAngle());
}

void VaultFSM::transitionTo(State next, unsigned long nowMs) {
  _state = next;
  _stateEnteredMs = nowMs;
  pushTelemetry();
}

void VaultFSM::handleKeyInput(uint8_t digit, unsigned long nowMs) {
  if (_pinIndex < VaultConfig::PIN_LENGTH) {
    _enteredPin[_pinIndex++] = digit;
    _buzzer.play(BuzzerFeedback::Pattern::KEY_PRESS);
  }
  if (_pinIndex >= VaultConfig::PIN_LENGTH) {
    checkPin();
  }
}

void VaultFSM::checkPin() {
  bool match = true;
  for (uint8_t i = 0; i < VaultConfig::PIN_LENGTH; i++) {
    if (_enteredPin[i] != VaultConfig::SECRET_PIN[i]) {
      match = false;
      break;
    }
  }
  _pinIndex = 0;
  unsigned long nowMs = millis();

  if (match) {
    _failedAttempts = 0;
    _buzzer.play(BuzzerFeedback::Pattern::PIN_OK);
    transitionTo(State::ANALOG_REQ, nowMs);
  } else {
    if (_failedAttempts < VaultConfig::MAX_FAILED_ATTEMPTS) {
      _failedAttempts++;
    }
    if (_failedAttempts >= VaultConfig::MAX_FAILED_ATTEMPTS) {
      _inLockout = true;
      _servo.lockImmediate();
      _buzzer.play(BuzzerFeedback::Pattern::TAMPER_ALARM);
      transitionTo(State::TAMPER_ALARM, nowMs);
    } else {
      _buzzer.play(BuzzerFeedback::Pattern::ACCESS_DENIED);
      transitionTo(State::ACCESS_DENIED, nowMs);
    }
  }
}

void VaultFSM::update(unsigned long nowMs) {
  // 1. Live wire-cut & tamper supervision (highest priority in every state)
  if (_watchdog.isAnyFault() || _analog.isLineFault()) {
    if (_state != State::TAMPER_ALARM) {
      Serial.printf("[FSM] TAMPER! wireFlt=%d mot=%d ldrFlt=%d (ldr=%d)\n",
                    _watchdog.isWireFault(),
                    _watchdog.isMotionTamper(),
                    _analog.isLineFault(),
                    _analog.rawValue());
      _servo.lockImmediate();
      _pinIndex = 0;
      _buzzer.play(BuzzerFeedback::Pattern::TAMPER_ALARM);
      transitionTo(State::TAMPER_ALARM, nowMs);
    }
    return;
  }

  // 2. State machine transitions
  switch (_state) {
    case State::TAMPER_ALARM: {
      // Fault has cleared; hold BTN1 + BTN3 for 1.5s to disarm alarm
      if (_buttons[0]->isHeld() && _buttons[2]->isHeld()) {
        if (_resetHoldStartMs == 0) _resetHoldStartMs = nowMs;
        if (nowMs - _resetHoldStartMs >= 1500) {
          _resetHoldStartMs = 0;
          _failedAttempts = 0;
          _inLockout = false;
          _buzzer.stop();
          transitionTo(State::LOCKED, nowMs);
        }
      } else {
        _resetHoldStartMs = 0;
      }
      break;
    }

    case State::LOCKED: {
      if (_inLockout) {
        if (nowMs - _stateEnteredMs >= VaultConfig::LOCKOUT_DURATION_MS) {
          _inLockout = false;
          _failedAttempts = 0;
        }
        break;
      }
      for (uint8_t i = 0; i < 3; i++) {
        if (_buttons[i]->wasPressed()) {
          _pinIndex = 0;
          transitionTo(State::KEY_ENTRY, nowMs);
          handleKeyInput(i + 1, nowMs);
          break;
        }
      }
      break;
    }

    case State::KEY_ENTRY: {
      for (uint8_t i = 0; i < 3; i++) {
        if (_buttons[i]->wasPressed()) {
          handleKeyInput(i + 1, nowMs);
          break;
        }
      }
      // Idle timeout back to LOCKED
      if (_state == State::KEY_ENTRY && (nowMs - _stateEnteredMs >= VaultConfig::ANALOG_TIMEOUT_MS)) {
        _pinIndex = 0;
        transitionTo(State::LOCKED, nowMs);
      }
      break;
    }

    case State::ANALOG_REQ: {
      if (_analog.isConditionMet()) {
        _servo.unlock();
        _buzzer.play(BuzzerFeedback::Pattern::UNLOCK_CHIME);
        transitionTo(State::UNLOCKED, nowMs);
      } else if (nowMs - _stateEnteredMs >= VaultConfig::ANALOG_TIMEOUT_MS) {
        _buzzer.play(BuzzerFeedback::Pattern::ACCESS_DENIED);
        transitionTo(State::LOCKED, nowMs);
      }
      break;
    }

    case State::ACCESS_DENIED: {
      if (nowMs - _stateEnteredMs >= VaultConfig::DENIED_DISPLAY_MS) {
        transitionTo(State::LOCKED, nowMs);
      }
      break;
    }

    case State::UNLOCKED: {
      bool manualLock = false;
      for (uint8_t i = 0; i < 3; i++) {
        if (_buttons[i]->wasPressed()) manualLock = true;
      }
      if (manualLock || (nowMs - _stateEnteredMs >= VaultConfig::AUTO_RELOCK_MS)) {
        _servo.lockImmediate();
        _buzzer.play(BuzzerFeedback::Pattern::KEY_PRESS);
        transitionTo(State::LOCKED, nowMs);
      }
      break;
    }
  }
}
