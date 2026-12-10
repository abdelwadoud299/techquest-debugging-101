/*
 * TechQuest 2026 - Smart IoT Multi-Factor Safe Lock (Team 19: Debugging 101)
 * Abdelwadoud: FSM, NVS persistence, non-blocking millis() scheduling
 * Eyad:        MQTT/HTTP telemetry, OLED HMI, buzzer feedback
 * Mohaned:     Dual-breadboard power isolation & sensor/fault wiring
 */
#include <Arduino.h>
#include <Wire.h>
#include "pins.h"
#include "VaultConfig.h"
#include "DebouncedButton.h"
#include "AnalogGuard.h"
#include "I2CWatchdog.h"
#include "ServoLatch.h"
#include "BuzzerFeedback.h"
#include "OledHMI.h"
#include "TelemetryClient.h"
#include "VaultStorage.h"
#include "VaultFSM.h"

DebouncedButton btn1(PIN_BTN_1, VaultConfig::DEBOUNCE_MS);
DebouncedButton btn2(PIN_BTN_2, VaultConfig::DEBOUNCE_MS);
DebouncedButton btn3(PIN_BTN_3, VaultConfig::DEBOUNCE_MS);
DebouncedButton* buttonPtrs[3] = { &btn1, &btn2, &btn3 };

AnalogGuard     analogGuard(PIN_LDR_ADC,
                            VaultConfig::ADC_FAULT_LOW,
                            VaultConfig::ADC_FAULT_HIGH,
                            VaultConfig::LDR_HYST_LOW,
                            VaultConfig::LDR_HYST_HIGH);

I2CWatchdog     i2cWatchdog(ADDR_OLED,
                            ADDR_MPU,
                            VaultConfig::I2C_POLL_MS,
                            VaultConfig::MPU_SHOCK_G);

ServoLatch      servoLatch(PIN_SERVO_PWM);
BuzzerFeedback  buzzer(PIN_BUZZER);
OledHMI         oledHmi(ADDR_OLED);
VaultStorage    vaultStorage;

TelemetryClient telemetry(VaultConfig::WIFI_SSID,
                          VaultConfig::WIFI_PASS,
                          MQTT_BROKER,
                          MQTT_PORT,
                          MQTT_TOPIC,
                          HTTP_TELEMETRY_URL,
                          VaultConfig::TELEMETRY_PERIOD_MS);

VaultFSM        vaultFsm(buttonPtrs, analogGuard, i2cWatchdog, servoLatch, buzzer, telemetry, vaultStorage);

unsigned long lastAnalogMs  = 0;
unsigned long lastDisplayMs = 0;
unsigned long lastDebugMs   = 0;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n[Debugging 101 | Team %d] Smart Safe Booting...\n", TEAM_NUMBER);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  btn1.begin();
  btn2.begin();
  btn3.begin();
  analogGuard.begin();
  i2cWatchdog.begin();
  servoLatch.begin();
  buzzer.begin();
  oledHmi.begin();
  vaultStorage.begin();
  telemetry.begin();
  vaultFsm.begin();

  Serial.println("[Debugging 101] All subsystems ready.");
}

void loop() {
  unsigned long now = millis();

  btn1.update(now);
  btn2.update(now);
  btn3.update(now);

  if (now - lastAnalogMs >= 50) {
    lastAnalogMs = now;
    analogGuard.update();
  }

  i2cWatchdog.update(now);
  vaultFsm.update(now);
  servoLatch.update(now);
  buzzer.update(now);

  telemetry.update(now,
                   vaultFsm.stateName(),
                   vaultFsm.isTamperActive(),
                   vaultFsm.failedAttempts(),
                   analogGuard.rawValue(),
                   servoLatch.currentAngle());

  if (now - lastDisplayMs >= 200) {
    lastDisplayMs = now;
    oledHmi.render(i2cWatchdog.isOledPresent(),
                   vaultFsm.stateName(),
                   vaultFsm.enteredDigits(),
                   vaultFsm.enteredCount(),
                   VaultConfig::PIN_LENGTH,
                   VaultConfig::SHOW_PIN_ON_OLED,
                   analogGuard.rawValue(),
                   vaultFsm.failedAttempts(),
                   telemetry.isMqttConnected(),
                   telemetry.isWifiConnected());
  }

  if (now - lastDebugMs >= 1000) {
    lastDebugMs = now;
    Serial.printf("[DBG] state=%s pin=%d/%d fail=%d ldr=%d(ok=%d,flt=%d) oled=%d mpu=%d wireFlt=%d mot=%d servo=%d wifi=%d mqtt=%d\n",
                  vaultFsm.stateName(),
                  vaultFsm.enteredCount(),
                  VaultConfig::PIN_LENGTH,
                  vaultFsm.failedAttempts(),
                  analogGuard.rawValue(),
                  analogGuard.isConditionMet(),
                  analogGuard.isLineFault(),
                  i2cWatchdog.isOledPresent(),
                  i2cWatchdog.isMpuPresent(),
                  i2cWatchdog.isWireFault(),
                  i2cWatchdog.isMotionTamper(),
                  servoLatch.currentAngle(),
                  telemetry.isWifiConnected(),
                  telemetry.isMqttConnected());
  }
}
