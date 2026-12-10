#include "AnalogGuard.h"

AnalogGuard::AnalogGuard(int adcPin, int faultLow, int faultHigh, int hystLow, int hystHigh)
  : _pin(adcPin),
    _faultLow(faultLow),
    _faultHigh(faultHigh),
    _hystLow(hystLow),
    _hystHigh(hystHigh),
    _raw(0),
    _faultCount(0),
    _lineFault(false),
    _conditionMet(false) {}

void AnalogGuard::begin() {
  analogReadResolution(12);
  _raw = analogRead(_pin);
}

void AnalogGuard::update() {
  _raw = analogRead(_pin);

  // Require 3 consecutive out-of-bounds readings (~150ms <= 500ms) for wire-cut / short
  if (_raw < _faultLow || _raw > _faultHigh) {
    if (_faultCount < 5) _faultCount++;
    if (_faultCount >= 3) {
      _lineFault = true;
    }
  } else {
    _faultCount = 0;
    _lineFault = false;
  }

  // Hysteresis filter for environmental factor
  if (!_conditionMet && _raw >= _hystHigh) {
    _conditionMet = true;
  } else if (_conditionMet && _raw <= _hystLow) {
    _conditionMet = false;
  }
}
