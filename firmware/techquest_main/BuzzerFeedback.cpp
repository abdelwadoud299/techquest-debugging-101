#include "BuzzerFeedback.h"

BuzzerFeedback::BuzzerFeedback(int pin)
  : _pin(pin), _active(Pattern::NONE), _step(0), _stepStartMs(0), _alarmHigh(false) {}

void BuzzerFeedback::begin() {
  pinMode(_pin, OUTPUT);
  noTone(_pin);
}

void BuzzerFeedback::play(Pattern pattern) {
  _active = pattern;
  _step = 0;
  _stepStartMs = millis();

  switch (pattern) {
    case Pattern::KEY_PRESS:
      tone(_pin, 1200);
      break;
    case Pattern::PIN_OK:
      tone(_pin, 1400);
      break;
    case Pattern::UNLOCK_CHIME:
      tone(_pin, 1000);
      break;
    case Pattern::ACCESS_DENIED:
      tone(_pin, 300);
      break;
    case Pattern::TAMPER_ALARM:
      _alarmHigh = true;
      tone(_pin, 2000);
      break;
    case Pattern::NONE:
    default:
      noTone(_pin);
      break;
  }
}

void BuzzerFeedback::stop() {
  _active = Pattern::NONE;
  noTone(_pin);
}

void BuzzerFeedback::update(unsigned long nowMs) {
  if (_active == Pattern::NONE) return;
  unsigned long elapsed = nowMs - _stepStartMs;

  switch (_active) {
    case Pattern::KEY_PRESS:
      if (elapsed >= 45) stop();
      break;

    case Pattern::PIN_OK:
      if (_step == 0 && elapsed >= 80) {
        _step = 1;
        _stepStartMs = nowMs;
        tone(_pin, 1800);
      } else if (_step == 1 && elapsed >= 100) {
        stop();
      }
      break;

    case Pattern::UNLOCK_CHIME:
      if (_step == 0 && elapsed >= 100) {
        _step = 1;
        _stepStartMs = nowMs;
        tone(_pin, 1500);
      } else if (_step == 1 && elapsed >= 160) {
        stop();
      }
      break;

    case Pattern::ACCESS_DENIED:
      if (elapsed >= 350) stop();
      break;

    case Pattern::TAMPER_ALARM:
      if (elapsed >= 180) {
        _stepStartMs = nowMs;
        _alarmHigh = !_alarmHigh;
        tone(_pin, _alarmHigh ? 2000 : 1350);
      }
      break;

    case Pattern::NONE:
    default:
      break;
  }
}
