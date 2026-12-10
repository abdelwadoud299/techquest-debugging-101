#pragma once
#include <Arduino.h>
#include <ESP32Servo.h>

class ServoLatch {
public:
  explicit ServoLatch(int pin);
  void begin();
  void lockImmediate();
  void unlockImmediate();
  void unlock();
  void update(unsigned long nowMs);

  int currentAngle() const { return _currentAngle; }
  bool isUnlocked() const { return _targetAngle >= 90; }

private:
  int _pin;
  Servo _servo;
  int _currentAngle;
  int _targetAngle;
  unsigned long _lastStepMs;
};
