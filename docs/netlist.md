# Hardware Netlist & Wiring Plan — Team 19 (Debugging 101)

**MCU:** 30-Pin ESP32-S DevKit V1 (3.3V logic)  
**Selected Core Components (Zero Decoys):**
1. `0.96"` I2C OLED (`0x3C`) — 3.3V
2. `MPU-6050 / GY-521` IMU (`0x68`) — 3.3V
3. `Photoresistor (LDR)` module (from 37-in-1 kit) — 3.3V, ADC1
4. `Passive Buzzer` module (from 37-in-1 kit, *not* the bagged active buzzer) — 3.3V
5. `SG90 180° Micro-Servo` — 5V (`VIN`) power, 3.3V PWM signal
6. `3× Tactile Pushbuttons` (2 blue, 1 grey) — `INPUT_PULLUP` to `GND`

*(Rejected decoys: bagged active buzzer with white sticker, 5V-only relay/modules, continuous-rotation servos, ADC2 pins.)*

---

## Power Rails (CRITICAL — Read Before Powering)
| Rail | ESP32 Pin | Connected Modules |
|---|---|---|
| **3.3V Rail** | `3V3` | OLED `VCC`, MPU-6050 `VCC`, Photoresistor `VCC/+`, Passive Buzzer `VCC/+` |
| **5V Direct** | `VIN` | SG90 Servo `Red (5V)` **ONLY** *(Do NOT connect `VIN` to the `3.3V` rail!)* |
| **Common GND** | `GND` | OLED `GND`, MPU-6050 `GND`, Photoresistor `GND/-`, Passive Buzzer `GND/-`, SG90 `Brown (GND)`, 1 leg of each Pushbutton (`BTN1`, `BTN2`, `BTN3`) |

---

## Signal Netlist
| Net Name | ESP32 Pin | Target Module & Pin | Notes / Safety Rule |
|---|---|---|---|
| `I2C_SDA` | `GPIO21` | OLED `SDA` + MPU-6050 `SDA` | Shared I2C bus, watched `≤ 500 ms` |
| `I2C_SCL` | `GPIO22` | OLED `SCL` + MPU-6050 `SCL` | Shared I2C bus, watched `≤ 500 ms` |
| `LDR_SIG` | `GPIO34` | Photoresistor `S` (Analog Out) | **ADC1** (Wi-Fi safe), input-only |
| `BTN_1` | `GPIO26` | Pushbutton 1 (other leg → `GND`) | Internal `INPUT_PULLUP` |
| `BTN_2` | `GPIO27` | Pushbutton 2 (other leg → `GND`) | Internal `INPUT_PULLUP` |
| `BTN_3` | `GPIO14` | Pushbutton 3 (other leg → `GND`) | Internal `INPUT_PULLUP` |
| `SERVO_PWM` | `GPIO13` | SG90 `Orange (Signal)` | `0°` = LOCKED, `90°` = UNLOCKED |
| `BUZZER_PWM` | `GPIO25` | Passive Buzzer `S` | Multi-tone PWM (`ledcWriteTone`) |

---

## Breadboard Layout Tip (30-Pin ESP32)
- The 30-pin ESP32 spans most rows of a 400-point breadboard. Place it straddling the center trench with **1 free row** on one side, or use **M-F Dupont jumpers** directly from the ESP32 header pins for I2C/power if rows are tight.
- Keep **SG90 `Red` (`VIN`)** and **SG90 `Brown` (`GND`)** on direct jumpers to `VIN` and `GND` so servo current spikes don't couple into the I2C bus.
