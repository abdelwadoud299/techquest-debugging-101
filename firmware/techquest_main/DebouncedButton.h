#pragma once
#include <Arduino.h>

class DebouncedButton {
public:
  DebouncedButton(int pin, unsigned long debounceMs = 25);
  void begin();
  void update(unsigned long nowMs);
  bool wasPressed();
  bool isHeld() const;

private:
  int _pin;
  unsigned long _debounceMs;
  int _lastReading;
  int _stableState;
  unsigned long _lastChangeMs;
  unsigned long _lastAcceptedMs;
  bool _pressedEdge;
};
