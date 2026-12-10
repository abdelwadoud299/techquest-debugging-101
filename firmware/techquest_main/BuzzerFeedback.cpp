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

  // Eyad: skipped the bagged active buzzer (only 1 fixed tone) and used the
  // passive piezo from the 37-in-1 box; 2.5-3.6 kHz is way louder on this board.
  switch (pattern) {
    case Pattern::KEY_PRESS:
      tone(_pin, 2700);
      break;
    case Pattern::PIN_OK:
      tone(_pin, 2700);
      break;
    case Pattern::UNLOCK_CHIME:
      tone(_pin, 2500);
      break;
    case Pattern::ACCESS_DENIED:
      tone(_pin, 1800);
      break;
    case Pattern::TAMPER_ALARM:
      _alarmHigh = true;
      tone(_pin, 3600);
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
      if (elapsed >= 55) stop();
      break;

    case Pattern::PIN_OK:
      if (_step == 0 && elapsed >= 90) {
        _step = 1;
        _stepStartMs = nowMs;
        tone(_pin, 3400);
      } else if (_step == 1 && elapsed >= 120) {
        stop();
      }
      break;

    case Pattern::UNLOCK_CHIME:
      if (_step == 0 && elapsed >= 110) {
        _step = 1;
        _stepStartMs = nowMs;
        tone(_pin, 3500);
      } else if (_step == 1 && elapsed >= 180) {
        stop();
      }
      break;

    case Pattern::ACCESS_DENIED:
      if (_step == 0 && elapsed >= 150) {
        _step = 1;
        _stepStartMs = nowMs;
        tone(_pin, 1200);
      } else if (_step == 1 && elapsed >= 220) {
        stop();
      }
      break;

    case Pattern::TAMPER_ALARM:
      if (elapsed >= 160) {
        _stepStartMs = nowMs;
        _alarmHigh = !_alarmHigh;
        tone(_pin, _alarmHigh ? 3600 : 2800);
      }
      break;

    case Pattern::NONE:
    default:
      break;
  }
}
