#pragma once
#include <Arduino.h>

class BuzzerFeedback {
public:
  enum class Pattern {
    NONE,
    KEY_PRESS,
    PIN_OK,
    UNLOCK_CHIME,
    ACCESS_DENIED,
    TAMPER_ALARM
  };

  explicit BuzzerFeedback(int pin);
  void begin();
  void play(Pattern pattern);
  void stop();
  void update(unsigned long nowMs);

private:
  int _pin;
  Pattern _active;
  uint8_t _step;
  unsigned long _stepStartMs;
  bool _alarmHigh;
};
