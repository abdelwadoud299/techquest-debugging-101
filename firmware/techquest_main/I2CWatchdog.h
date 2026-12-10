#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

class I2CWatchdog {
public:
  I2CWatchdog(uint8_t oledAddr, uint8_t mpuAddr, unsigned long pollMs, float shockDelta);
  void begin();
  void update(unsigned long nowMs);

  bool isOledPresent() const { return _oledOk; }
  bool isMpuPresent()  const { return _mpuOk; }
  bool isWireFault()   const { return _wireFault; }
  bool isMotionTamper() const { return _motionTamper; }
  bool isAnyFault()    const { return _wireFault || _motionTamper; }

private:
  bool pingAddress(uint8_t addr);

  uint8_t _oledAddr;
  uint8_t _mpuAddr;
  unsigned long _pollMs;
  unsigned long _lastPollMs;
  float _shockDelta;

  bool _oledPresentAtBoot;
  bool _mpuPresentAtBoot;
  bool _oledOk;
  bool _mpuOk;
  uint8_t _missCount;
  uint8_t _shockCount;
  bool _wireFault;
  bool _motionTamper;
  Adafruit_MPU6050 _mpu;
};
