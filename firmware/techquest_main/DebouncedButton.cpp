#include "DebouncedButton.h"

DebouncedButton::DebouncedButton(int pin, unsigned long debounceMs)
  : _pin(pin),
    _debounceMs(debounceMs),
    _lastReading(HIGH),
    _stableState(HIGH),
    _lastChangeMs(0),
    _pressedEdge(false) {}

void DebouncedButton::begin() {
  pinMode(_pin, INPUT_PULLUP);
  _lastReading = digitalRead(_pin);
  _stableState = _lastReading;
}

void DebouncedButton::update(unsigned long nowMs) {
  int reading = digitalRead(_pin);
  if (reading != _lastReading) {
    _lastChangeMs = nowMs;
    _lastReading = reading;
  }

  if ((nowMs - _lastChangeMs) >= _debounceMs) {
    if (reading != _stableState) {
      _stableState = reading;
      if (_stableState == LOW) {
        _pressedEdge = true;
      }
    }
  }
}

bool DebouncedButton::wasPressed() {
  if (_pressedEdge) {
    _pressedEdge = false;
    return true;
  }
  return false;
}

bool DebouncedButton::isHeld() const {
  return _stableState == LOW;
}
