# Smart IoT Multi-Factor Safe Lock

![Platform: ESP32-WROOM-32](https://img.shields.io/badge/platform-ESP32--WROOM--32-informational) ![Language: C++ (Arduino)](https://img.shields.io/badge/language-C%2B%2B%20(Arduino)-informational) ![Build: Arduino IDE 2.x](https://img.shields.io/badge/build-Arduino%20IDE%202.x-informational) ![TechQuest 2026: 2nd place](https://img.shields.io/badge/TechQuest%202026-2nd%20place-success)

**Team 19 "Debugging 101"** · TechQuest 2026 · **Second place**

An ESP32 safe lock that needs a 4-digit keypad code **and** a light-sensor condition to open, supervises its own sensor wiring and motion while locked, survives USB power cuts without losing its security state, and pushes every state change to a live MQTT topic.

Built, wired, flashed and submitted in one day at TechQuest 2026 (Creativa Giza, EME Innovation Labs, December 2026) on a 30-pin ESP32-WROOM-32 DevKit V1, using only the parts in the organizers' kit. The team placed **second**.

![Bench prototype of the assembled safe lock](docs/bench_prototype.png)

Bench prototype: two breadboards carrying the ESP32, the 0.96 in OLED, the SG90 latch servo, the three debounced pushbuttons and the LDR module.

## At a glance

| Item | Detail |
|---|---|
| Platform | 30-pin ESP32-WROOM-32 DevKit V1 (ESP32 Dev Module) |
| Language | C++ (Arduino framework) |
| Build tooling | Arduino IDE 2.x, ESP32 Arduino core |
| Competition result | TechQuest 2026, second place, Team 19 "Debugging 101" |
| Factor 1 | 4-digit code entered on three debounced pushbuttons |
| Factor 2 | Photoresistor reports a covered sensor within 15 s of the correct code |
| Tamper response | 200 ms on shock or I2C wire cut, 150 ms on analog wire cut, immediate on the third wrong code |
| Power-cut behaviour | Security state restored from NVS before the first loop pass |

## Contents

1. [What the build does, and what it defends against](#1-what-the-build-does-and-what-it-defends-against)
2. [Architecture](#2-architecture)
3. [Hardware](#3-hardware)
4. [Telemetry](#4-telemetry)
5. [Build and flash](#5-build-and-flash)
6. [Repo map](#6-repo-map)
7. [Team and contributors](#7-team-and-contributors)
8. [Known weaknesses and fixes](#8-known-weaknesses-and-fixes)

---

## 1. What the build does, and what it defends against

Opening the safe is a two-factor sequence:

1. **Something you know:** the 4-digit code entered on three debounced pushbuttons (`VaultConfig.h:10-12`, `VaultFSM.cpp:95-124`).
2. **Something about the environment:** the photoresistor must report a covered sensor (raw ADC ≥ 2300, with a 1900 release threshold for hysteresis) within 15 s of the correct code (thresholds at `VaultConfig.h:34-35`, logic at `VaultFSM.cpp:186-196`). Cover the LDR and the servo latch ramps from 0° (locked) to 90° (unlocked).

The threat model assumes an attacker standing at the bench with hands on the hardware and access to the USB cable. Each attack in the organizers' surprise challenges has a detection path and a bounded response time:

| Attack | Detection | Code | Response time |
|---|---|---|---|
| Code guessing / brute force | 3rd wrong code arms the alarm; the keypad is then drained on every pass so queued presses cannot fire later | `VaultConfig.h:15`, `VaultFSM.cpp:110-122`, `VaultFSM.cpp:146-150` | Immediate on the 3rd wrong code, then a 30 s `TAMPER_ALARM` lockout |
| USB power-cut bypass | Security state is restored from NVS in `begin()` before the first `loop()` pass | `VaultFSM.cpp:28-56`, `VaultStorage.cpp:3-17` | At boot, before any input is accepted |
| Physical shock / tilt | MPU-6050 acceleration magnitude > 1.85 g, confirmed on 2 consecutive samples | `I2CWatchdog.cpp:62-76`, `VaultConfig.h:38` | 200 ms (2 samples × 100 ms poll) |
| Live sensor wire cut, I2C bus | 2 consecutive NACKs from the OLED (`0x3C`) or the MPU (`0x68`), or both silent | `I2CWatchdog.cpp:39-60`, `VaultConfig.h:23` | 200 ms (2 samples × 100 ms poll) |
| Live sensor wire cut, analog line | LDR reading outside 10..4085 for 3 consecutive samples | `AnalogGuard.cpp:19-34`, `VaultConfig.h:30-31`, sampled every 50 ms at `techquest_main.ino:85` | 150 ms (3 samples × 50 ms) |

`TAMPER_ALARM` does four things in one transition: commands the servo to 0°, starts the alternating siren, sets `tamper_alert` in telemetry, and writes the state to NVS (`VaultFSM.cpp:128-142`). Because the fault check sits above the state switch (`VaultFSM.cpp:126-142`), the alarm re-arms on every pass while the fault persists, so the 30 s timer only runs out after the wiring is repaired.

Two behaviours are deliberate rather than defects:

- **The safe stays unlocked across a power cut while `UNLOCKED`.** That is surprise challenge A: pull USB for 3 s while open and the servo returns to 90° on reboot (`VaultFSM.cpp:45-50`). The exposure is bounded by `AUTO_RELOCK_MS = 60000` (`VaultConfig.h:20`).
- **A power cut during the alarm restores the alarm, not a clean lock.** `savedTamper || state == TAMPER_ALARM` is checked first (`VaultFSM.cpp:39-44`), so pulling the cable is never a way out of the lockout.

Not defended: reading the firmware image off the flash (the code is compiled in), eavesdropping on the telemetry link (plaintext MQTT), and servo removal (the reported angle is the commanded angle, there is no position feedback). See [Known weaknesses](#8-known-weaknesses-and-fixes).

---

## 2. Architecture

### Classes

Nine classes, each owning one device or one policy, constructed once in `techquest_main.ino:21-50` and wired together by reference. There is no global mutable state outside the FSM.

| Class | Files | Responsibility | Owner |
|---|---|---|---|
| `VaultFSM` | `VaultFSM.h/.cpp` | Six-state machine, PIN check, fault priority, NVS transitions | Abdelwadoud |
| `DebouncedButton` | `DebouncedButton.h/.cpp` | 50 ms debounce plus a 180 ms per-button cooldown (`DebouncedButton.cpp:25-33`) | Abdelwadoud |
| `VaultStorage` | `VaultStorage.h/.cpp` | NVS persistence of state, failures and tamper flag | Abdelwadoud |
| `ServoLatch` | `ServoLatch.h/.cpp` | Non-blocking servo ramp, 0° / 90° latch | Abdelwadoud |
| `AnalogGuard` | `AnalogGuard.h/.cpp` | LDR sampling, wire-fault window, hysteresis filter | Mohanad |
| `I2CWatchdog` | `I2CWatchdog.h/.cpp` | Bus ping, MPU-6050 shock detection, 50 ms bus timeout | Mohanad |
| `OledHMI` | `OledHMI.h/.cpp` | 128×64 status screen, masked PIN, hot-reconnect recovery | Eyad |
| `BuzzerFeedback` | `BuzzerFeedback.h/.cpp` | Five non-blocking tone patterns | Eyad |
| `TelemetryClient` | `TelemetryClient.h/.cpp` | Wi-Fi, MQTT with LWT, HTTPS fallback | Eyad |

`docs/architecture.puml` is the same map as a diagram (`docs/architecture.png`).

### The loop

`loop()` contains no `delay()` and no blocking wait on a timer. Every subsystem is a `update(nowMs)` call that compares `millis()` against a stored timestamp and returns immediately when nothing is due (`techquest_main.ino:78-134`). The only `delay()` in the sketch is the 200 ms boot settle in `setup()` (`techquest_main.ino:58`).

| Work | Cadence | Where |
|---|---|---|
| Button sampling, FSM, servo ramp, buzzer pattern, telemetry service | every pass | `techquest_main.ino:81-100` |
| LDR sample | every 50 ms | `techquest_main.ino:85-88` |
| I2C ping + MPU read | every 100 ms | `I2CWatchdog.cpp:40`, `VaultConfig.h:23` |
| OLED render | every 200 ms | `techquest_main.ino:102-114` |
| Debug line | every 1000 ms | `techquest_main.ino:116-133` |
| MQTT status push | every 4000 ms, plus one immediately on every state transition | `VaultConfig.h:24`, `VaultFSM.cpp:82` |

The loop period itself was never measured on the bench, so treat the 200 ms OLED refresh as the slowest visible cadence rather than a loop-time guarantee. What the code does bound is the blocking operations: the I2C bus timeout is cut to 50 ms (`I2CWatchdog.cpp:27`) so a pulled SDA or SCL line cannot stall the loop, the MQTT socket timeout is 10 s (`TelemetryClient.cpp:42`), and the HTTPS fallback POST is capped at 2 s (`TelemetryClient.cpp:86-91`).

### State machine

Six states (`VaultFSM.h:13-20`), diagram in `docs/fsm_state.png`, source in `docs/fsm_state.puml`:

```text
LOCKED ──button──▶ KEY_ENTRY ──code ok──▶ ANALOG_REQ ──LDR >= 2300──▶ UNLOCKED
  ▲                   │                      │                          │
  │                   ├─wrong code──────────▶│ ACCESS_DENIED ──2 s──────┤
  │                   └─15 s idle────────────┘                          │
  └───────────────any button, or 60 s─────────────────────────────────┘
        any state + (I2C NACK | LDR fault | shock | 3 wrong codes)
                              ▼
                        TAMPER_ALARM ──30 s + faults clear──▶ LOCKED
```

Transitions of note:

- `LOCKED → KEY_ENTRY` happens on the first digit, which is consumed in the same pass (`VaultFSM.cpp:160-170`), so the first press is not lost.
- `KEY_ENTRY` and `ANALOG_REQ` both time out after 15 s (`VaultConfig.h:19`, `VaultFSM.cpp:179-182` and `191-194`), so a half-entered code cannot be resumed minutes later.
- `ACCESS_DENIED` holds the error on screen for 2 s and ignores input while it does (`VaultFSM.cpp:198-203`).
- `UNLOCKED` relocks on any button or after 60 s (`VaultFSM.cpp:205-216`).

### NVS persistence

`Preferences` under namespace `team19-safe` (`VaultStorage.h:13`), three keys: `state`, `fails`, `tamper` (`VaultStorage.cpp:7-17`). The write happens inside `transitionTo()` (`VaultFSM.cpp:78-83`), so every state change and every failed-attempt increment is durable before the next loop pass. On boot the FSM restores tamper first, then unlocked, then locked (`VaultFSM.cpp:39-55`).

---

## 3. Hardware

Everything came out of the competition kit: one 30-pin ESP32-WROOM-32, one 400-point breadboard, one 37-in-1 sensor module set and a handful of Dupont jumpers.

### Pin map

| Net | ESP32 pin | Module pin | Note |
|---|---|---|---|
| `I2C_SDA` | GPIO21 | OLED `SDA`, MPU-6050 `SDA` | shared bus, polled every 100 ms |
| `I2C_SCL` | GPIO22 | OLED `SCL`, MPU-6050 `SCL` | shared bus, 50 ms timeout |
| `LDR_SIG` | GPIO34 | LDR module `AO` | **ADC1_CH6**, input-only, no internal pull |
| `BTN_1` | GPIO26 | button 1 leg | `INPUT_PULLUP`, other leg to GND |
| `BTN_2` | GPIO27 | button 2 leg | `INPUT_PULLUP` |
| `BTN_3` | GPIO14 | button 3 leg | `INPUT_PULLUP` |
| `SERVO_PWM` | GPIO13 | SG90 orange | 50 Hz, 500–2400 µs, 0° = locked |
| `BUZZER_PWM` | GPIO25 | passive buzzer `S` | `tone()`, 1.2–3.6 kHz |

Sources: `firmware/techquest_main/pins.h:23-39` and `docs/netlist.md:26-35`. OLED is at `0x3C`, MPU-6050 at `0x68`, so the two share the bus with no address conflict.

### The two-rail split

| Rail | Source | Loads |
|---|---|---|
| 3V3 | ESP32 `3V3` | OLED, MPU-6050, LDR module, passive buzzer |
| 5V | ESP32 `VIN` | SG90 servo only |
| GND | ESP32 `GND` | everything, including one leg of each button |

The servo is the only 5 V part and the only part that draws current spikes, so it sits on `VIN` with its own direct jumpers while every logic device stays on `3V3` (`docs/netlist.md:16-21`). Mixing them, or powering the servo from `3V3`, is the usual way this build browns out mid-demo. The servo signal stays 3.3 V logic, which the SG90 accepts.

### Why ADC1

The LDR is on GPIO34, an **ADC1** channel. On the ESP32, ADC2 is claimed by the Wi-Fi driver: while the radio is on, ADC2 reads fail or return garbage. Since the whole point of this build is that telemetry is always connected, an ADC2 pin would have made the second factor unreliable exactly when the device is doing its job (`pins.h:12`, `docs/inventory.md:51`). GPIO34 is also input-only with no internal pull-up, which is fine for an analog input.

### Parts chosen, and parts rejected

| Decision | Reason |
|---|---|
| LDR on ADC1 GPIO34, not an ADC2 pin | ADC2 is unusable while Wi-Fi is active (`pins.h:12`) |
| LDR, not the DHT11 | DHT11 updates at about 1 Hz, too slow to gate an unlock step (`AnalogGuard.cpp:22-24`) |
| LDR, not the sound sensor | the mic false-triggered on lab noise (`AnalogGuard.cpp:22-24`) |
| Passive piezo, not the bagged active buzzer | the active buzzer has one fixed tone; five distinct patterns need a frequency-controlled part (`BuzzerFeedback.cpp:16-17`) |
| 180° SG90, not a continuous-rotation servo | a continuous servo cannot hold a repeatable 0° / 90° latch position (`docs/netlist.md:12`) |
| 3.3 V logic modules only | ESP32 GPIO is not 5 V tolerant; the 5 V-only relay and module variants were left in the box (`pins.h:8`, `docs/netlist.md:12`) |
| MPU-6050 and OLED on one I2C bus | addresses `0x3C` and `0x68` do not collide, and one bus keeps two GPIOs free on a 30-pin board (`docs/inventory.md:56`) |

![Wiring schematic and bench prototype](docs/wokwi_schematic.png)

The generated schematic is `docs/wokwi_schematic.png` (source `docs/wokwi_diagram.json`), the physical build is `docs/bench_prototype.png`, and an alternate wiring render is `docs/esp32_team19_wiring.png`.

---

## 4. Telemetry

The device publishes its full security state to a public HiveMQ broker and falls back to an HTTPS endpoint when port 1883 is blocked.

| Field | Value | Source |
|---|---|---|
| Broker | `broker.hivemq.com:1883` | `pins.h:18-19` |
| Topic | `techquest2026/smartsafe/team-19/status` | `pins.h:20` |
| Client ID | `TechQuest-T19-<eFuse MAC>` so two boards never collide | `TelemetryClient.cpp:33-37` |
| QoS / retain | QoS 1, not retained | `TelemetryClient.cpp:74` |
| Keepalive / buffer | 15 s, 512 bytes | `TelemetryClient.cpp:40-41` |
| Cadence | every 4 s, plus immediately on every state transition | `VaultConfig.h:24`, `VaultFSM.cpp:82` |
| Fallback | `POST https://techquest-portal-production.up.railway.app/api/telemetry/19` | `pins.h:21`, `TelemetryClient.cpp:82-96` |

Payload (`TelemetryClient.cpp:103-108`):

```json
{
  "safe_state": "UNLOCKED",
  "tamper_alert": false,
  "failed_attempts": 0,
  "ambient_sensor_value": 2870,
  "servo_angle": 90
}
```

`safe_state` is the FSM state name (`VaultFSM.cpp:58-68`), `ambient_sensor_value` is the raw 12-bit LDR reading, and `servo_angle` is the commanded angle, which ramps in 5° steps every 10 ms, so a subscriber sees the intermediate values of an unlock rather than a single jump (`ServoLatch.cpp:28-41`).

**Last will.** The MQTT connect registers a will on the same topic (`TelemetryClient.cpp:70-74`):

```json
{"safe_state":"OFFLINE","tamper_alert":false,"failed_attempts":0,"ambient_sensor_value":0,"servo_angle":0}
```

If the board loses power or Wi-Fi, the broker publishes `OFFLINE` for it, so a dashboard never shows a stale `UNLOCKED` for a dead device.

**Fallback.** When Wi-Fi is up but MQTT is not connected, `publishNow()` POSTs the same JSON to the Railway endpoint instead of dropping the event (`TelemetryClient.cpp:116-122`). Wi-Fi is retried every 5 s and MQTT every 3 s, both non-blocking (`VaultConfig.h:25-26`, `TelemetryClient.cpp:53-80`).

The OLED header shows which path is live: `MQTT:OK`, `HTTP:OK`, or `OFFLINE` (`OledHMI.cpp:51-61`). Six captured portal states are in `docs/team19_mqtt_telemetry_collage.png`.

---

## 5. Build and flash

**Board:** ESP32 Dev Module (30-pin ESP32-WROOM-32 DevKit V1). Open `firmware/techquest_main/techquest_main.ino` in Arduino IDE 2.x; the folder name matches the sketch name, so it opens directly.

**Upload speed:** 921600 normally. If uploads fail on a breadboard build, drop to 115200 (`docs/DAY1_HANDOFF_AND_DAY2_PITCH_GUIDE.md:41`).

**Libraries** (Library Manager):

| Library | Why |
|---|---|
| PubSubClient (Nick O'Leary) | MQTT client, last will, keepalive |
| ArduinoJson 7.x | `JsonDocument` without a template argument is the v7 API (`TelemetryClient.cpp:103`) |
| Adafruit SSD1306 + Adafruit GFX Library | OLED driver |
| Adafruit MPU-6050 | pulls Adafruit Unified Sensor and Adafruit BusIO |
| ESP32Servo | `setPeriodHertz` / `attach(pin, 500, 2400)` (`ServoLatch.cpp:7-8`) |

Built into the ESP32 core, nothing to install: `WiFi`, `Wire`, `HTTPClient`, `WiFiClientSecure`, `Preferences`.

**Wi-Fi credentials** are stored in `VaultConfig.h:6-7`; see weakness 1 before this configuration is published anywhere.

**Bring-up order.** Flash `firmware/smoke_tests/i2c_oled_scan/i2c_oled_scan.ino` first. It scans the whole bus and prints every address that ACKs, then draws a test screen. Expect `0x3C` and `0x68`; anything else means a jumper or a power rail problem, not a firmware problem.

### Reading the serial line

115200 baud. `scripts/serial_mon.py` is a pyserial-free monitor that finds `/dev/ttyUSB*` or `/dev/ttyACM*` and prints the stream. Or use the IDE monitor.

The boot sequence prints `[Debugging 101 | Team 19] Smart Safe Booting...`, then `All subsystems ready.`, with an `[NVS] Restored ...` line telling you which state came back from flash (`techquest_main.ino:59-75`, `VaultFSM.cpp:44-54`).

Once running, one line per second (`techquest_main.ino:118-132`):

```text
[DBG] state=LOCKED pin=0/4 fail=0 ldr=1412(ok=0,flt=0) oled=1 mpu=1 wireFlt=0 mot=0 servo=0 wifi=1 mqtt=1
```

| Field | Meaning |
|---|---|
| `state` | FSM state name |
| `pin` | digits entered / required |
| `fail` | failed attempts, capped at 3 |
| `ldr` | raw 12-bit LDR value |
| `ok` | LDR unlock condition currently met |
| `flt` | LDR line fault (wire cut or short) |
| `oled`, `mpu` | 1 = device ACKed on the last ping |
| `wireFlt` | I2C wire fault latched |
| `mot` | motion tamper latched |
| `servo` | commanded angle |
| `wifi`, `mqtt` | link state |

Event lines are prefixed `[FSM] TAMPER!`, `[MQTT] -> <payload>`, `[MQTT] Connected as ...`, `[MQTT] Connect failed rc=<n>` and `[HTTP] POST -> <code>`, which is enough to tell a wiring fault from a broker problem during a demo (`VaultFSM.cpp:130`, `TelemetryClient.cpp:75-93`).

---

## 6. Repo map

| Path | What it is |
|---|---|
| `firmware/techquest_main/` | The submitted firmware: 21 files, one `.ino` plus nine class pairs, `pins.h` and `VaultConfig.h` |
| `firmware/smoke_tests/i2c_oled_scan/` | I2C bus scan and OLED bring-up test |
| `docs/netlist.md` | Power rails and signal netlist, safety rules per net |
| `docs/inventory.md` | Kit inventory and ESP32 pin cautions from Day 1 |
| `docs/DAY1_HANDOFF_AND_DAY2_PITCH_GUIDE.md` | Day 1 results, calibration numbers, per-member Q&A prep |
| `docs/architecture.puml` / `.png` | Class diagram and ownership split |
| `docs/fsm_state.puml` / `.png` | State machine diagram |
| `docs/wokwi_diagram.json`, `docs/wokwi_schematic.png` | Circuit schematic |
| `docs/bench_prototype.png`, `docs/esp32_team19_wiring.png` | Physical build photos and render |
| `docs/team19_technical_report.tex` | LaTeX source of the technical report |
| `docs/team19_technical_report.pdf` | 3-page report built from the `.tex` |
| `submission/techquest_team19_firmware.zip` | Submission archive, a byte-identical copy of `firmware/techquest_main/` (checked with `diff -r`) |
| `docs/team19_mqtt_telemetry_collage.png` | Six portal captures: `KEY_ENTRY`, `ACCESS_DENIED`, `TAMPER_ALARM`, `LOCKED` recovery, `UNLOCKED` at 5°, `UNLOCKED` at 90° |
| `Presentations/` | Deck history `Presentation_V_1.html` to `V_9.html`, two PPTX builds, `Presentation_Day2.html` and `Presentation_Day222222222_updated.html`. `V_9` is the final competition deck: 7 slides in 7:00 plus a Q&A block |
| `scripts/serial_mon.py` | Serial monitor at 115200 without extra Python packages |

Not in the repo: a license file, CI, and any automated test beyond the I2C smoke test.

---

## 7. Team and contributors

| Member | GitHub | Owns | Files |
|---|---|---|---|
| **Abdelwadoud** | [@abdelwadoud299](https://github.com/abdelwadoud299) | FSM, NVS persistence, non-blocking scheduling, input and latch | `VaultFSM`, `DebouncedButton`, `VaultStorage`, `ServoLatch` |
| **Mohanad** | not linked in the repository | Hardware and fault supervision: power isolation, sensor wiring, bus and line checks | `I2CWatchdog`, `AnalogGuard`, `docs/netlist.md` |
| **Eyad** | [@Eyad-Attwa231](https://github.com/Eyad-Attwa231) | IoT and local HMI: display, audio feedback, MQTT/HTTP telemetry | `OledHMI`, `BuzzerFeedback`, `TelemetryClient` |

`@abdelwadoud299` owns the repository; its commit history carries his commits under the author name `Abdelwadoud` and Eyad's under `Eyad-Attwa231`. No GitHub account for Mohanad is linked in the history.

The split is also drawn in `docs/architecture.puml` and restated in the report.

---

## 8. Known weaknesses and fixes

These are the weaknesses of the submitted build, listed in the order they should be fixed.

| # | Weakness | Where | Fix |
|---|---|---|---|
| 1 | Wi-Fi SSID and password are committed in plaintext | `VaultConfig.h:6-7` | Move to a `secrets.h` that is already gitignored (`.gitignore:10`) or to NVS provisioning, and rotate the network password |
| 2 | The unlock code is compiled in and compared in the clear, so it can be read out of a firmware dump | `VaultConfig.h:11`, `VaultFSM.cpp:96-102` | Store a salted hash in NVS and compare hashes |
| 3 | The keyspace is 81 codes (3 buttons, 4 digits) and the lockout is a fixed 30 s, so a full sweep is about 13.5 minutes of tapping (derived from the constants, not measured) | `VaultConfig.h:10-11,15,18` | 5+ digit code and exponential backoff, or a lockout that persists a deadline in NVS |
| 4 | MQTT runs in plaintext on a public broker with no credentials, and the topic is guessable | `pins.h:18-20` | TLS on 8883, per-team credentials, topic ACL |
| 5 | The HTTPS fallback disables certificate validation | `TelemetryClient.cpp:85` | Pin the CA with `setCACert` |
| 6 | Network I/O shares the loop with fault supervision: an MQTT connect or a fallback POST can stall the pass for seconds | `TelemetryClient.cpp:61-96`, `techquest_main.ino:95-100` | Move telemetry to its own FreeRTOS task fed by a queue |
| 7 | No hardware watchdog, so a wedged loop never reboots | `techquest_main.ino:78-134` | Enable `esp_task_wdt` and feed it in the loop |
| 8 | Shock detection depends on the MPU being present at boot; if it is missing then, the device runs without the shock factor and only flags a fault when both I2C devices are gone | `I2CWatchdog.cpp:47-50,63` | Fail closed: refuse to leave `LOCKED` unless both devices ACKed at boot |
| 9 | The servo has no position feedback, so `servo_angle` in telemetry is the commanded angle and a cut servo lead is undetectable | `ServoLatch.h:14-15` | Add a limit switch or a current sense on the servo rail |
| 10 | The OLED PIN mask is compile-time; turning it on leaks the code on the display | `VaultConfig.h:12`, `OledHMI.cpp:73-86` | Keep the mask unconditional and drop the flag |
