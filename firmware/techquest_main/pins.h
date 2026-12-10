#pragma once

/*
 * 30-Pin ESP32 DevKit V1 Pin Map & Hardware Safety Guards
 * Team 19: Debugging 101 (TechQuest Competition 2026)
 *
 * CAUTIONS:
 * 1. ESP32 GPIO is 3.3V logic (NOT 5V tolerant). Power SG90 servo from VIN (5V), sensors from 3V3.
 * 2. Never use GPIO6-11 (connected to internal SPI flash).
 * 3. Avoid GPIO1 (TX0) and GPIO3 (RX0) when using Serial.
 * 4. Avoid strapping pins (GPIO0, GPIO2, GPIO5, GPIO12, GPIO15) for sensors that hold a level at boot.
 * 5. Analog sensors MUST use ADC1 (GPIO32, 33, 34, 35, 36, 39) because ADC2 fails while Wi-Fi is active.
 * 6. GPIO34, 35, 36, 39 are INPUT-ONLY and have NO internal pull-up/pull-down resistors.
 */

// --- Team & Telemetry Constants ---
constexpr int         TEAM_NUMBER      = 19;
constexpr const char* MQTT_BROKER      = "broker.hivemq.com";
constexpr int         MQTT_PORT        = 1883;
constexpr const char* MQTT_TOPIC       = "techquest2026/smartsafe/team-19/status";
constexpr const char* HTTP_TELEMETRY_URL = "https://techquest-portal-production.up.railway.app/api/telemetry/19";

// --- I2C Bus (Shared: OLED 0x3C, MPU-6050 0x68) ---
constexpr int PIN_I2C_SDA   = 21;
constexpr int PIN_I2C_SCL   = 22;
constexpr uint8_t ADDR_OLED = 0x3C;
constexpr uint8_t ADDR_MPU  = 0x68;

// --- ADC1 Analog Sensor (Wi-Fi Safe) ---
constexpr int PIN_LDR_ADC   = 34; // Photoresistor (LDR) module analog output

// --- Tactile Pushbuttons (INPUT_PULLUP, active LOW) ---
constexpr int PIN_BTN_1     = 26; // Digit '1'
constexpr int PIN_BTN_2     = 27; // Digit '2'
constexpr int PIN_BTN_3     = 14; // Digit '3'

// --- Actuators (PWM) ---
constexpr int PIN_SERVO_PWM = 13; // SG90 180-deg micro-servo (power from VIN 5V)
constexpr int PIN_BUZZER    = 25; // Passive buzzer (37-in-1 kit)
