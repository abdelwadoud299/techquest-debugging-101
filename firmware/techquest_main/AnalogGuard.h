#pragma once
#include <Arduino.h>

class AnalogGuard {
public:
  AnalogGuard(int adcPin, int faultLow, int faultHigh, int hystLow, int hystHigh);
  void begin();
  void update();

  int  rawValue() const { return _raw; }
  bool isLineFault() const { return _lineFault; }
  bool isConditionMet() const { return _conditionMet; }

private:
  int  _pin;
  int  _faultLow;
  int  _faultHigh;
  int  _hystLow;
  int  _hystHigh;
  int  _raw;
  uint8_t _faultCount;
  bool _lineFault;
  bool _conditionMet;
};
