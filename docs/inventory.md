# INVENTORY HANDOFF: Hardware for Competition Build

## Context
The team is in the middle of a hardware competition (type/theme not yet specified). This inventory comes from 4 photos. Use it to propose buildable projects, wiring plans and code using ONLY these parts. Items marked (?) are unverified.

## KEY FACTS
- The only visible microcontroller is a **30-pin ESP32 dev board**, NOT an Arduino. The sensor kit is sold "for Arduino", but no Arduino board appears in the photos. Write code for ESP32 (Arduino framework / PlatformIO or MicroPython).
- ESP32 GPIO is 3.3V logic and is NOT 5V tolerant. The kit modules are designed for 5V Arduino, so check each one.
- Wi-Fi and Bluetooth are on-board, which allows IoT dashboards, phone control, MQTT and web servers.

## 1. Microcontroller
- **ESP32 DevKit, 30-pin version** (ESP32-WROOM-32 module, 15 pins per side, micro-USB, EN + BOOT buttons, still in the anti-static bag). It looks like an ESP32 DevKit V1 clone. The USB-UART chip (CP2102 or CH340) is unconfirmed. If the COM port doesn't show up, install that driver.
- Blue USB cable (USB-A to presumably micro-USB) for power and programming.

### 30-pin ESP32 pinout reference (typical DevKit V1 layout, verify against the silkscreen)
- Left side: EN, VP (GPIO36), VN (GPIO39), GPIO34, GPIO35, GPIO32, GPIO33, GPIO25, GPIO26, GPIO27, GPIO14, GPIO12, GPIO13, GND, VIN (5V)
- Right side: GPIO23, GPIO22, TX0 (GPIO1), RX0 (GPIO3), GPIO21, GPIO19, GPIO18, GPIO5, GPIO17, GPIO16, GPIO4, GPIO2, GPIO15, GND, 3V3
- GPIO6-11 are NOT broken out (used by the on-board flash). Never use them.
- Default I2C: SDA = GPIO21, SCL = GPIO22.
- Total usable GPIO is lower than on a 38-pin board, so plan pin allocation carefully. Use I2C modules and shared buses where possible.

## 2. Prototyping
- 1x half-size breadboard (~400 tie points). A 30-pin ESP32 is wide and may cover most of it, leaving few free rows. Consider jumpers straight from the board's pins.
- 40-pin rainbow Dupont ribbon (male-to-female, appears to be 20cm) plus a second ribbon of the same style (male-to-male at one end in some photos). Both are partly separated, plus a few loose jumpers.
- No resistors, LEDs, capacitors or external power supply were visible. Check the box compartments.

## 3. Loose modules (clearly visible)
| Item | Notes |
|---|---|
| PIR motion sensor (HC-SR501 style) | 5V power (VIN), 3.3V output. Two trim pots: sensitivity and delay. |
| MPU-6050 / GY-521 (?) | 6-axis accelerometer + gyro, I2C, address 0x68. Check the chip marking. |
| 0.96" OLED, 128x64, I2C (SSD1306 probably) | 3.3V. SDA=GPIO21, SCL=GPIO22, address 0x3C. |
| SG90 micro servo + horns/screws | Power from the VIN (5V) pin, NOT 3.3V. Signal on any PWM-capable GPIO. |
| Buzzer module (bagged, 3-pin) | Probably active. Verify active vs passive. |
| Tactile push buttons with caps (blue, grey) | At least 3, for user input. |

## 4. 37-in-1 Sensor Kit (HW-A017). Catalog from the label sheet
IMPORTANT: this is the printed catalog. Only 1-2 modules were visible in the box compartments. Physically count which modules are actually present.

- **Input / switches:** Joystick (XY), Button, Touch, Tap module, Tilt switch (mercury-type label), Ball switch, Reed switch, Mini Reed, Shock/vibration switch, Rotary encoder
- **Light:** Photoresistor, Light blocking (photo-interrupter), Flame sensor, Laser emitter, IR emitter (TR emission), IR receiver, Avoid (IR obstacle), Tracking (IR line-follow)
- **Sound:** Bigsound (high-sensitivity mic), Small sound (mic), Active buzzer, Passive buzzer
- **Magnetic:** Hall magnetic (digital), Linear Hall, Analog Hall
- **Temperature / humidity:** DS18B20 (digital), Digital temp (thermistor w/ comparator), Analog temp (thermistor), DHT11 (temp + humidity)
- **Heart rate:** Heartbeat (finger pulse sensor)
- **Outputs:** Relay, RGB LED, SMD RGB, 7-color flash LED, Two-color LED (big), Two-color LED (small), Light Cup (magic light cup, two-module pair)

## 5. ESP32 (30-pin) compatibility cautions
1. Never feed 5V into a GPIO. Power 5V modules from VIN and check their output levels. PIR is fine (3.3V out). Most digital KY modules work at 3.3V.
2. Relay module: usually a 5V coil (power from VIN). A 3.3V signal often works but is not guaranteed. Test it.
3. Analog sensors: use ADC1 pins (GPIO32, 33, 34, 35, 36, 39). ADC2 pins don't work while Wi-Fi is on. The ESP32 ADC is non-linear and 12-bit, so calibrate.
4. GPIO34, 35, 36, 39 are input-only with no internal pull-ups. Good for analog sensors and buttons with external pull-ups.
5. Strapping pins GPIO0, 2, 5, 12, 15: avoid for sensors that hold a level at boot. GPIO12 high at boot can cause a boot failure.
6. GPIO1 and GPIO3 (TX0/RX0) are used for USB serial. Avoid them if you use Serial.
7. Servo or relay plus Wi-Fi can brown out the board. Keep the servo on 5V and avoid heavy loads from USB.
8. I2C devices (OLED + MPU6050) share one bus: SDA=21, SCL=22, addresses 0x3C and 0x68, no conflict.
9. Sound sensors and Hall switches have both digital threshold and analog outputs.
10. DHT11 is slow (about 1Hz) and low accuracy. DS18B20 needs a 4.7k pull-up (may be on-module).

## 6. Missing / not seen
Arduino board, ultrasonic sensor (HC-SR04), LCD1602, DC motors / motor driver, battery pack, resistors, LEDs (besides modules), SD card, camera, GPS.
Anything needed from this list has to be sourced or worked around.

## 7. Suggested project directions (to refine once the competition theme is known)
- Smart security / intrusion system: PIR + laser + reed switch + vibration + buzzer + OLED status + Wi-Fi alerts
- Environmental monitor: DHT11 + DS18B20 + photoresistor + flame + sound level, OLED display, web dashboard
- Gesture / tilt-controlled servo with MPU6050 and joystick
- Health monitor: heartbeat sensor + temperature + OLED + Bluetooth/Wi-Fi
- Smart door/safe: Hall/reed + rotary encoder code lock + servo latch + relay
- Obstacle-avoid / line-follow bot concept (needs motors, not available)

## 8. Questions to ask the team
1. What is the competition theme, judging criteria and time left?
2. Can the team buy extra parts? Is an Arduino Uno/Nano available?
3. How many kit modules are physically present? (Photograph the compartments.)
4. Preferred language: Arduino C++ or MicroPython?
5. Is a phone / laptop / Wi-Fi available at the venue for dashboards?

## Requested output from you
Propose the 3 best projects for the theme, with a parts list from the above, a pin map for the 30-pin ESP32 (respecting the pin cautions in section 5), wiring steps, and full code. Prioritize reliability and demo-ability within the time limit.
