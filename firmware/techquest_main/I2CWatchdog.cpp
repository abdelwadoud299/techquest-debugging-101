#include "I2CWatchdog.h"
#include <math.h>

I2CWatchdog::I2CWatchdog(uint8_t oledAddr, uint8_t mpuAddr, unsigned long pollMs, float shockDelta)
  : _oledAddr(oledAddr),
    _mpuAddr(mpuAddr),
    _pollMs(pollMs),
    _lastPollMs(0),
    _shockDelta(shockDelta),
    _oledPresentAtBoot(false),
    _mpuPresentAtBoot(false),
    _oledOk(false),
    _mpuOk(false),
    _missCount(0),
    _shockCount(0),
    _wireFault(false),
    _motionTamper(false) {}

bool I2CWatchdog::pingAddress(uint8_t addr) {
  Wire.beginTransmission(addr);
  return (Wire.endTransmission() == 0);
}

void I2CWatchdog::begin() {
  // Abdelwadoud: keep I2C timeout short (50ms) so a pulled SDA/SCL wire never stalls
  // the main loop like it would on bare-metal STM32/ESP32 without bus recovery.
  Wire.setTimeOut(50);
  _oledPresentAtBoot = pingAddress(_oledAddr);
  _mpuPresentAtBoot  = pingAddress(_mpuAddr);
  _oledOk = _oledPresentAtBoot;
  _mpuOk  = _mpuPresentAtBoot;

  if (_mpuPresentAtBoot && _mpu.begin(_mpuAddr, &Wire)) {
    _mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    _mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }
}

void I2CWatchdog::update(unsigned long nowMs) {
  if (nowMs - _lastPollMs < _pollMs) return;
  _lastPollMs = nowMs;

  _oledOk = pingAddress(_oledAddr);
  _mpuOk  = pingAddress(_mpuAddr);

  // If any device that was connected at boot stops ACKing, flag I2C wire-cut
  bool expectedOledLost = (_oledPresentAtBoot && !_oledOk);
  bool expectedMpuLost  = (_mpuPresentAtBoot  && !_mpuOk);
  // Also fault if neither device is responding
  bool busDead = (!_oledOk && !_mpuOk);

  // Require 2 consecutive failed pings (200ms <= 500ms) to ignore 1-frame wiggles
  bool missing = expectedOledLost || expectedMpuLost || busDead;
  if (missing) {
    if (_missCount < 5) _missCount++;
    if (_missCount >= 2) _wireFault = true;
  } else {
    _missCount = 0;
    _wireFault = false;
  }

  _motionTamper = false;
  if (_mpuPresentAtBoot && _mpuOk) {
    sensors_event_t a, g, temp;
    if (_mpu.getEvent(&a, &g, &temp)) {
      float mag = sqrtf(a.acceleration.x * a.acceleration.x +
                        a.acceleration.y * a.acceleration.y +
                        a.acceleration.z * a.acceleration.z);
      if (mag > (_shockDelta * 9.81f)) {
        if (_shockCount < 5) _shockCount++;
        if (_shockCount >= 2) _motionTamper = true;
      } else {
        _shockCount = 0;
      }
    }
  }
}
