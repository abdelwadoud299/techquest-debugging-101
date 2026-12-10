#include "ServoLatch.h"

ServoLatch::ServoLatch(int pin)
  : _pin(pin), _currentAngle(0), _targetAngle(0), _lastStepMs(0) {}

void ServoLatch::begin() {
  _servo.setPeriodHertz(50);
  _servo.attach(_pin, 500, 2400);
  lockImmediate();
}

void ServoLatch::lockImmediate() {
  _targetAngle = 0;
  _currentAngle = 0;
  _servo.write(0);
}

void ServoLatch::unlockImmediate() {
  _targetAngle = 90;
  _currentAngle = 90;
  _servo.write(90);
}

void ServoLatch::unlock() {
  _targetAngle = 90;
}

void ServoLatch::update(unsigned long nowMs) {
  if (_currentAngle == _targetAngle) return;
  if (nowMs - _lastStepMs < 10) return;  // Smooth ramp to avoid brownout
  _lastStepMs = nowMs;

  if (_currentAngle < _targetAngle) {
    _currentAngle += 5;
    if (_currentAngle > _targetAngle) _currentAngle = _targetAngle;
  } else {
    _currentAngle -= 5;
    if (_currentAngle < _targetAngle) _currentAngle = _targetAngle;
  }
  _servo.write(_currentAngle);
}
