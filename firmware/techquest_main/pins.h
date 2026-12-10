#pragma once

/*
 * 30-Pin ESP32 DevKit V1 Pin Map & Hardware Safety Guards
 * Team: Debugging 101 (TechQuest Competition)
 *
 * CAUTIONS:
 * 1. ESP32 GPIO is 3.3V logic (NOT 5V tolerant). Power 5V modules from VIN, check signal levels.
 * 2. Never use GPIO6-11 (connected to internal SPI flash).
 * 3. Avoid GPIO1 (TX0) and GPIO3 (RX0) when using Serial.
 * 4. Avoid strapping pins (GPIO0, GPIO2, GPIO5, GPIO12, GPIO15) for sensors that hold a level at boot.
 *    Especially GPIO12 HIGH at boot can cause boot failure.
 * 5. Analog sensors MUST use ADC1 (GPIO32, 33, 34, 35, 36, 39) because ADC2 fails while Wi-Fi is active.
 * 6. GPIO34, 35, 36, 39 are INPUT-ONLY and have NO internal pull-up/pull-down resistors.
 */

// --- I2C Bus (Shared: OLED 0x3C, MPU-6050 0x68) ---
constexpr int PIN_I2C_SDA = 21;
constexpr int PIN_I2C_SCL = 22;

// --- ADC1 Analog / Input-Only Pins (Safe with Wi-Fi) ---
constexpr int PIN_ANALOG_1 = 36; // VP (input-only, no internal pull-up)
constexpr int PIN_ANALOG_2 = 39; // VN (input-only, no internal pull-up)
constexpr int PIN_ANALOG_3 = 34; // Input-only, no internal pull-up
constexpr int PIN_ANALOG_4 = 35; // Input-only, no internal pull-up
constexpr int PIN_ADC_32   = 32; // ADC1 + digital I/O
constexpr int PIN_ADC_33   = 33; // ADC1 + digital I/O

// --- Safe General-Purpose Digital I/O & PWM ---
constexpr int PIN_PWM_SERVO = 13; // SG90 Servo (power servo from VIN 5V, not 3.3V)
constexpr int PIN_BUZZER    = 25; // Active/Passive buzzer
constexpr int PIN_BTN_1     = 26; // Tactile button (use INPUT_PULLUP)
constexpr int PIN_BTN_2     = 27; // Tactile button (use INPUT_PULLUP)
constexpr int PIN_SENSOR_1  = 14; // PIR / DHT11 / Reed / Digital sensor
constexpr int PIN_SENSOR_2  = 16; // Digital sensor / UART2 RX
constexpr int PIN_SENSOR_3  = 17; // Digital sensor / UART2 TX
constexpr int PIN_ACTUATOR  = 18; // Relay / LED module
constexpr int PIN_AUX_19    = 19; // Auxiliary digital I/O
constexpr int PIN_AUX_23    = 23; // Auxiliary digital I/O
constexpr int PIN_AUX_4     = 4;  // Auxiliary digital I/O (ADC2 - avoid analog if Wi-Fi is on)
