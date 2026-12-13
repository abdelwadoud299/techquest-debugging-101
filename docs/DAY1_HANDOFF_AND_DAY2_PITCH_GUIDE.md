# TechQuest 2026 — Day 1 Handoff & Day 2 Presentation Guide
**Team 19: Debugging 101** | **Members:** Abdelwadoud (Firmware/FSM), Mohaned (Hardware/Faults), Eyad (IoT/HMI)  
**Repository:** `https://github.com/abdelwadoud299/techquest-debugging-101`

---

## 1. Quick Context of Everything Accomplished on Day 1
We built, tested, and submitted an open-frame **Smart IoT Multi-Factor Safe Lock** on a **30-pin ESP32-WROOM-32** (`ESP32 Dev Module`), passing all core requirements and both **Hour 4 Surprise Challenges (A & B)**.

### Submitted Deliverables (`/submit`)
1. **Firmware Archive:** `submission/techquest_team19_firmware.zip` (21 files in `techquest_main/`, clean OOP C++, zero `build/` artifacts, zero honey-tokens).
2. **Demo Video:** Bench demo showing PIN, LDR, `0°→90°` servo, NVS power-cut recovery, and `TAMPER_ALARM` anti-bypass lockout.
3. **MQTT Telemetry Proof:** `docs/team19_mqtt_telemetry_collage.png` (6 zoomed portal captures covering `KEY_ENTRY`, `ACCESS_DENIED`, `TAMPER_ALARM`, `LOCKED` recovery, `UNLOCKED` ramping `5°`, and `UNLOCKED` `90°`).
4. **Technical Report:** `docs/team19_technical_report.pdf` (3-page LaTeX report with Wokwi schematic, live bench photo, pin table, PlantUML FSM & OOP architecture diagrams, and decoy rejection justification).

---

## 2. Exact Hardware & Calibration Facts (For Slides & Day 2 Q&A)
- **Secret PIN:** `1-2-3-1` (`BTN1=GPIO26`, `BTN2=GPIO27`, `BTN3=GPIO14`, `INPUT_PULLUP` to `GND`).
- **Factor 2 (Analog):** Photoresistor (LDR) on **`GPIO34` (`ADC1_CH6`)**.
  - Measured values: Room light `~1400`, Flashlight `100–400`, Covered with finger `~3000`.
  - Hysteresis thresholds: `LDR_HYST_HIGH = 2300`, `LDR_HYST_LOW = 1900` (cover LDR to unlock).
  - Wire-cut supervision: `ADC < 10 || ADC > 4085` for 3 samples (`~150 ms ≤ 500 ms`).
- **I2C Shared Bus (`SDA=GPIO21`, `SCL=GPIO22`):**
  - `0.96"` OLED (`0x3C`) + `MPU-6050` (`0x68`).
  - `I2CWatchdog` polls every `100 ms` (`Wire.setTimeOut(50)`); 2 consecutive NACKs (`200 ms ≤ 500 ms`) trigger `TAMPER_ALARM`.
  - MPU-6050 shock threshold: `> 1.85g` (`200 ms` / 2 consecutive samples so button clicks don't false-trigger).
- **Actuators & Power Isolation:**
  - `SG90 180°` Servo signal on `GPIO13` (`0°` LOCKED ↔ `90°` UNLOCKED), powered from **`VIN` (5V)** — completely isolated from the **`3V3` rail** to prevent ESP32 brownouts.
  - `Passive Buzzer` on `GPIO25`, driven in `2.5–3.6 kHz` piezo resonant band via `tone()`.
- **IoT Connectivity:**
  - Wi-Fi: `"Giza-ITI"` / `"1T!00Net88#"` (non-blocking `5 s` retry).
  - MQTT: `broker.hivemq.com:1883`, topic `techquest2026/smartsafe/team-19/status`, eFuse MAC client ID, `512 B` buffer, LWT (`OFFLINE`), plus automatic **HTTPS POST fallback** to `https://techquest-portal-production.up.railway.app/api/telemetry/19`.
- **Hour 4 Surprise Challenges (A & B):**
  - `VaultStorage` (`Preferences.h`, namespace `"team19-safe"`) persists `safe_state`, `failed_attempts`, and `tamper_alert` in NVS flash.
  - **Surprise A:** Unplugging USB for 3s while `UNLOCKED` restores `UNLOCKED` (`90°` servo, OLED `UNLOCKED`, MQTT push) on reboot (`AUTO_RELOCK_MS = 60 s`).
  - **Surprise B:** `3` failed PINs, `> 1.85g` MPU shock, or `≤ 500 ms` I2C/LDR wire-cut triggers a **30-second `TAMPER_ALARM` lockout** (servo `0°`, siren, all keypad buttons ignored). Unplugging USB mid-alarm restores `TAMPER_ALARM` from NVS (anti-bypass).
- **Security & Integrity Notes:**
  - OLED masks PIN (`* * _ _`, `SHOW_PIN_ON_OLED = false`) and shows `FACTOR 2: PENDING` instead of hinting `COVER LDR`.
  - **Canary Trap Avoided:** The rulebook PDF footer contained fake canary strings (`OIS_CALIBRATION_TOKEN`, `ois-vault-nvs`, `techquest-vault-994`). None of these exist in our codebase.
  - **Flashing Note:** Use `UploadSpeed=115200` on `/dev/ttyUSB*` if `921600` drops on breadboard.

---

## 3. Day 2 Presentation Blueprint (40 Points Total — 7m Pitch + 5m Q&A)
Use the ready-made visuals in `docs/` directly in your slides:
- `docs/wokwi_schematic.png` — Clean circuit schematic
- `docs/bench_prototype.png` — Real hardware prototype photo
- `docs/fsm_state.png` — PlantUML FSM diagram
- `docs/architecture.png` — PlantUML OOP class & role ownership diagram
- `docs/team19_mqtt_telemetry_collage.png` — 6-state live MQTT proof

### Recommended Slide Deck Structure (7–8 Slides)
1. **Title & Team Split:** Team 19 (`Debugging 101`) — Abdelwadoud (FSM/NVS), Mohaned (Hardware/Faults), Eyad (IoT/HMI).
2. **System Architecture (`2A` — 5 pts):** Show `docs/architecture.png` + explain non-blocking `millis()` scheduling (zero `delay()` in `loop()`) and shared I2C bus arbitration (`0x3C` + `0x68` with `50 ms` bus timeout).
3. **Power Isolation & Hardware Schematic (`2A` — 5 pts):** Show `docs/wokwi_schematic.png` + `docs/bench_prototype.png`. Explain why `SG90` is on `VIN (5V)` while sensors/OLED/MPU are on `3V3` (eliminates brownout resets).
4. **Finite State Machine & NVS Recovery (`2A` — 5 pts):** Show `docs/fsm_state.png`. Walk through `LOCKED → KEY_ENTRY → ANALOG_REQ → UNLOCKED` and `TAMPER_ALARM` (30s anti-bypass NVS persistence).
5. **Component Selection & Decoy Rejection (`2B` — 15 pts):**
   - *Chosen:* LDR on **ADC1 (`GPIO34`)**, Passive Buzzer (`2.5–3.6 kHz`), `180°` SG90, MPU-6050 + OLED on shared I2C.
   - *Rejected Decoys:* **ADC2 pins** (fail when Wi-Fi is active), **Active single-tone buzzer** (cannot distinguish key/unlock/error/siren), **Continuous-rotation servo** (cannot hold deterministic `0°`/`90°`), **DHT11** (`1 Hz` too slow) / **Sound mic** (lab noise false triggers), **5V-only modules** (unsafe for 3.3V ESP32 GPIO).
6. **Live Wire-Cut Defense & Real-World Debugging (`2C` prep):**
   - `200 ms` I2C NACK watchdog, `150 ms` ADC1 bounds (`<10` / `>4085`), `200 ms` `>1.85g` MPU shock debounce (solved breadboard button-click false alarms!), `50 ms + 180 ms` button debounce cooldown.
7. **Live Cloud Telemetry (`docs/team19_mqtt_telemetry_collage.png`):** HiveMQ MQTT (`techquest2026/smartsafe/team-19/status`) + HTTPS fallback + LWT.

### Day 2 Individual Q&A Prep (`2C` — 10 pts)
- **Abdelwadoud (`VaultFSM`, `DebouncedButton`, `VaultStorage`, `ServoLatch`):** Be ready to explain state transitions, NVS `Preferences.h` anti-bypass restore, and button debounce + cooldown.
- **Mohaned (`I2CWatchdog`, `AnalogGuard`, wiring):** Be ready to explain ADC1 vs ADC2, `VIN` vs `3V3` isolation, LDR hysteresis (`1900–2300`), and `Wire.endTransmission()` NACK detection `≤ 200 ms`.
- **Eyad (`OledHMI`, `BuzzerFeedback`, `TelemetryClient`):** Be ready to explain OLED I2C hot-reconnect recovery, passive buzzer resonant frequencies (`2.5–3.6 kHz`), MAC-based MQTT client ID, LWT, and HTTPS fallback.
