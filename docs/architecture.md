# StopWatch OS – Architecture & Project Plan

A small custom "OS" for the **M5Stack StopWatch (SKU C152)**: a launcher with several apps,
focused on **power efficiency**, **maintainability** and a **clean separation of logic and rendering**.

---

## 1. Hardware overview

| Component | Details |
|---|---|
| SoC | ESP32-S3R8, dual-core LX7 @ 240 MHz, 16 MB flash, 8 MB octal PSRAM |
| Radio | Wi-Fi 4 (2.4 GHz), **Bluetooth 5 LE** (no Bluetooth Classic → no A2DP/SPP) |
| Display | 1.75" round AMOLED, 466×466, driver **CO5300** via QSPI |
| Touch | **CST820B** |
| Audio | codec **ES8311**, MEMS microphone, amplifier **AW8737A** + 1 W speaker (8 Ω) |
| Sensors | IMU **BMI270** (6-axis), RTC **RX8130CE** |
| Haptics | vibration motor (via `M5.Power.setVibration(...)`) |
| Power | power management **M5PM1**, IO expander **M5IOE1**, 450 mAh LiPo |
| Connectors | USB-C, Grove (HY2.0-4P), expansion bus on the back (2.54 mm, 7P + 6P) |

### Pins (according to the M5Stack docs, double-check before wiring)

- ES8311 I²C: SCL = G48, SDA = G47
- ES8311 I²S: MCLK = G18, BCLK = G17, ASDOUT = G16, LRCK = G15, DSDIN = G21
- Buttons: A = G2, B = G1
- Via the IO expander (M5IOE1): display power, display reset (PYG5), touch reset (PYG4),
  speaker amplifier enable (PYG10)

### Known pitfalls

- **Display/touch power and resets are on the IO expander**, not directly on the ESP32-S3 →
  without M5PM1/M5IOE1 init the display stays dark. That is why we use M5Unified/M5GFX instead of
  guessing drivers.
- **Black display after a cold boot (M5GFX 0.3.1):** after power-on the IO expander needs ~680 ms
  before it answers, but M5GFX only waits 500 ms. If `M5.begin()` runs right at the start of
  `setup()`, the display never gets power. A USB reset (e.g. after flashing) hides this, so always
  test with the power button too. Workaround: `board::waitForIoExpander()` before `M5.begin()`
  ([`src/board/DisplayPowerFix.hpp`](../src/board/DisplayPowerFix.hpp)), reported as
  [m5stack/M5GFX#466](https://github.com/m5stack/M5GFX/issues/466), tracked in #16.
- **BAT pin on the expansion bus:** on revision **v1.0** the pin labelled `BAT` is actually
  **5 V IN** → never connect a battery or a PPK2 acting as a battery there. Only **v1.0.1** marks the
  real battery pin as `*BAT`. **Check your revision!**
- **Battery current cannot be measured in software** (only percentage, charge state, voltage in mV)
  → a PPK2 is needed for power measurements.
- Only the **circle** of the square framebuffer is visible → no important content in the corners.
- **Wi-Fi and BLE share the radio and antenna** (coexistence) → using both at once costs throughput.
- The 1 W chamber speaker is fine for beeps and speech, not for enjoying music.

---

## 2. Toolchain: VS Code + PlatformIO

See [`platformio.ini`](../platformio.ini). Key decisions:

- **Platform: pioarduino 55.03.312** (Arduino-ESP32 3.3.12, ESP-IDF 5.5), pinned – the same base as
  the official factory demo. The official `espressif32` platform only ships Arduino core 2.x, while
  the M5Stack tutorials require core 3.3.7+.
- **Board `esp32s3box`**, because it has the same configuration (16 MB flash + 8 MB octal PSRAM).
- **M5Unified / M5GFX ≥ 0.3.1** support the StopWatch natively (`board_M5StopWatch`: IO expander,
  PMIC, display power, speaker enable, vibration, buttons, RTC). M5PM1/M5IOE1 are only added as
  separate libraries once we need features M5Unified does not cover (e.g. deep sleep details).
- The USB flags route `Serial` through the S3's native USB port.
- **`native` environment** for unit tests on the PC: only `*Engine.cpp` files are built, they must
  not include any Arduino/M5 headers.
- Porting Arduino examples: `.ino` → `src/main.cpp`, add `#include <Arduino.h>` and forward
  declarations for functions (PlatformIO does not generate them).
- On Windows, build from PowerShell or VS Code, not from Git Bash (the ESP-IDF tool installer
  refuses MSys/MinGW).

---

## 3. Bring-up checklist

1. Try the factory demo once to make sure the hardware works.
2. **Check the revision** (v1.0 vs. v1.0.1, BAT pin).
3. Flash the scaffold → verify display, touch and buttons.
4. Test vibration (`M5.Power.setVibration`) and a tone (`M5.Speaker`).
5. NimBLE scan → show results on the display.
6. Test light sleep and wake via button, and measure with the PPK2 (see section 8).

---

## 4. Architecture

### Core principles

1. **Logic ≠ rendering.** Every app consists of an **engine** (pure logic, knows neither the
   display nor the UI library) and a **view** (only draws, reads from the engine). When moving to
   LVGL, only the view gets replaced.
2. **Time does not come from rendering.** Clock, rhythm and timers run on `millis()` or hardware
   timers; the display just follows. Long frames must not shift the rhythm.
3. **Event-driven instead of polling.** Buttons, touch and IMU via interrupt or event.
4. **Central power policy.** Apps declare which resources they need, and the app manager switches
   off everything else.

### Layers

```
┌───────────────────────────────────────────────┐
│ Apps          Engine (logic)  +  View (UI)    │
├───────────────────────────────────────────────┤
│ App framework AppManager, launcher, events,   │
│               resource requests               │
├───────────────────────────────────────────────┤
│ Services      Power, BLE scanner, haptics/    │
│               audio, time/RTC, settings, sync │
├───────────────────────────────────────────────┤
│ HAL           M5Unified / M5GFX / M5PM1 /     │
│               M5IOE1 / NimBLE                 │
└───────────────────────────────────────────────┘
```

### Directory layout

```
src/
  main.cpp
  core/          AppManager, App interface, events, launcher
  services/      PowerService, BleScanService, HapticsService, AudioService,
                 TimeService, SettingsService
  apps/
    breath/      BreathEngine, BreathView, BreathApp
    metronome/   (uses a shared RhythmEngine)
    finder/      FinderEngine, FinderView
  ui/
    lvgl/        LVGL views (phase 3)
test/            unit tests for engines (run without hardware)
docs/
```

### Coding conventions

Enforced by [`.clang-format`](../.clang-format) (layout) and [`.clang-tidy`](../.clang-tidy) (naming):

| Element | Style | Example |
|---|---|---|
| Types, enum values | PascalCase | `BreathEngine`, `Phase::Hold` |
| Functions, methods | camelCase | `phaseChanged()` |
| Variables, parameters | camelCase | `nowMs` |
| Class members | `m` + PascalCase | `mPhaseStartMs` |
| Struct fields (plain data) | camelCase, no prefix | `event.timeMs` |
| Constants | `c` + PascalCase | `cMaxApps` |
| Preprocessor macros | UPPER_CASE | `MAX_APPS` |
| Files | `.hpp` / `.cpp`, named after the class | `BreathEngine.hpp` |

Layout: Allman braces, 4 spaces (no tabs), 100 columns, braces on every `if`/`for`/`while`.

### App interface

```cpp
struct ResourceRequest {
  bool display  = true;   // display on?
  bool ble      = false;  // BLE scan needed?
  bool wifi     = false;  // Wi-Fi needed?
  bool audio    = false;  // amplifier on?
  uint32_t cpuMhz = 80;   // requested clock
};

class App {
public:
  virtual ~App() = default;
  virtual const char* name() const = 0;
  virtual ResourceRequest resources() const = 0;
  virtual void onEnter() = 0;
  virtual void onLoop(uint32_t nowMs) = 0;   // logic update
  virtual void onEvent(const Event& e) = 0;  // button, touch, IMU, BLE …
  virtual void onExit() = 0;
};
```

The `AppManager` evaluates `resources()` and switches peripherals, CPU clock and radio accordingly.

### Engine example: breathing / metronome

```cpp
struct BreathPattern { uint16_t inMs, holdMs, outMs, hold2Ms; };
enum class Phase { In, Hold, Out, Hold2 };

class BreathEngine {
public:
  void start(const BreathPattern& p, uint32_t now);
  void stop();
  void update(uint32_t now);     // advance the phase
  Phase phase() const;
  float progress() const;        // 0..1 within the phase
  bool phaseChanged();           // edge → trigger tone/vibration
};
```

- The **metronome** is the same mechanism with a single phase and a fixed interval (BPM). The goal
  is a shared rhythm engine.
- **Outputs** on `phaseChanged()`: a short vibration pulse and/or tone, each switchable in settings.
- **Breathing mode without display:** the engine runs, the view sleeps, and output is vibration
  only (meditation with eyes closed) → the biggest power saving.
- Engines are testable without hardware (`test/`).

---

## 5. Power strategy

**Display**
- Default state "off". Switch on via button, touch or IMU gesture (lift).
- Black background, little lit area, dimmed brightness: on AMOLED only lit pixels draw current.
- Only redraw on changes (dirty flags). With LVGL, additionally limit the refresh period.

**CPU and radio**
- Automatic light sleep via ESP-IDF power management (`esp_pm_configure`, `light_sleep_enable`),
  plus frequency scaling (e.g. 80 MHz idle, 240 MHz while rendering).
- BLE scan with a duty cycle (e.g. scan 1 s, pause 10 s; tune to the finder's reaction time).
- Wi-Fi only for sync or NTP, then completely off.

**Peripherals**
- Speaker amplifier (AW8737A, enable via IO expander PYG10) only active during audio output.
- BMI270 as a wake source (any-motion, gestures in hardware).
- Deep sleep via M5PM1 for longer pauses, RTC wake for the alarm (details in the M5PM1/M5IOE1 guide).

**Approach:** measure every state with the PPK2 and prioritise the levers accordingly.

---

## 6. App roadmap

Tracked as [milestones](https://github.com/patrickaes/StopWatchOS/milestones) and
[issues](https://github.com/patrickaes/StopWatchOS/issues).

| Phase | App / step | Core | Notes |
|---|---|---|---|
| 1 | **Breathing / metronome** | rhythm engine, haptics, tone | modes: beat (BPM) and breathing (e.g. 4-4-6); tone and vibration switchable separately; rendering with M5GFX |
| 2 | **BLE scanner → finder** | NimBLE scan in its own task, device table (MAC, name, RSSI, last seen) | finder: vibrate when a known tag drops out (RSSI threshold + timeout) |
| 3 | **Move to LVGL** | see section 7 | engines stay unchanged |
| later | Clock & alarm | RTC, NTP, night mode | dimmed, alarm via vibration/tone |
| later | Voice memo | I²S recording, compression (Opus/ADPCM), flash storage, sync via Wi-Fi | limited storage without SD card |
| later | Assistant | push-to-talk → streaming to a local server (e.g. Whisper / Home Assistant) | on-device wake word is much harder |
| later | Spinning-top display | BLE central to an nRF52840 sensor top | live RPM, spin time, g-forces |
| later | Stopwatch, badge | simple | badge: AMOLED + black background |
| ideas | Fall detection, BLE HID remote | BMI270 pattern (free fall → impact → rest); NimBLE HID | fall: alerting only via a phone gateway, not reliable emergency protection |

---

## 7. Moving to LVGL (phase 3)

**Why:** a launcher with several apps, touch, swipes and animations is LVGL's core strength.
Moving away from M5GFX drawing code later means rewriting the view layer – but thanks to the
engine/view separation, only the views are affected.

**Steps**
1. Add LVGL 9 (create `lv_conf.h`, draw buffer in PSRAM).
2. **Flush callback:** push the rendered area to the display via M5GFX (`pushImage`).
3. **Input callback:** `M5.Touch` (and buttons as keypad/encoder).
4. Provide the **tick** and call `lv_timer_handler()` regularly.
5. Test with an `lv_arc`, then port the views one by one (breathing → `lv_arc`/animation,
   scanner → `lv_list`, launcher → screens with swipe transitions).
6. Limit the refresh period and pause the LVGL timer during idle phases (power).

Useful widgets for round displays: `lv_arc`, `lv_scale`, `lv_roller`.
Optional GUI designers: SquareLine Studio, EEZ Studio.

---

## 8. Power measurement with the Nordic PPK2 (nRF-PPK2)

**Mode:** source meter (the PPK2 replaces the battery and measures at the same time).

1. **Prepare the firmware**
   - Marker GPIOs: toggle a free pin on every state change (display on, BLE scan, sleep …).
     The PPK2's logic inputs D0–D7 show the markers in sync with the current curve.
   - No `while (!Serial)` in the code, otherwise the device hangs without USB.
2. **Disconnect USB** (flash, then unplug). As long as USB is connected, the measurement is worthless.
3. **Replace the battery**
   - Open the case, unplug the battery connector.
   - PPK2 **VOUT → battery plus on the board**, **GND → minus**, ideally via an adapter cable with
     a matching connector (check the connector type in the schematic). **Double-check polarity.**
   - Do **not** use the bus pin labelled `BAT` on a v1.0 board (that is 5 V IN).
4. **Logic cable:** connect the marker GPIOs to D0–D3, plus a common ground.
5. **Software:** nRF Connect for Desktop → Power Profiler → source meter, **3.8–4.0 V**
   (charged LiPo). Additionally test at ~3.5 V for low-battery behaviour.
6. **Plug in both USB cables on the PPK2:** with one cable it supplies up to 500 mA, with two up to
   1 A. The ESP32's Wi-Fi peaks need that, otherwise you risk a brownout.
7. **Evaluate:** mark the time range per state and read the average.
   Rough runtime = 450 mAh ÷ avg. current × 0.8.

The adapter cable can stay in the case as a measurement port after the first opening.

---

## 9. Open points / to check

- [x] Factory demo tried: display, touch, buttons and charging work (speaker not tested yet)
- [ ] Hardware revision (v1.0 / v1.0.1): the packaging sticker says **v1.0.1**, but the board
      silkscreen (`*BAT` vs. `BAT`) has not been checked yet → verify when the case is opened for
      the PPK2 measurement. Until then, treat the bus pin labelled `BAT` as 5 V IN.
- [ ] Check how the case opens using the structure files (screws vs. clips);
      there is no official opening guide yet
- [ ] Battery connector type according to the schematic → adapter cable for the PPK2
- [ ] M5PM1: available wake sources and deep sleep currents
- [x] Arduino core 2.x vs. 3.x → pioarduino with core 3.3 (see section 2)
- [ ] Display format and compression for voice memos

---

## 10. Links

- Product docs: https://docs.m5stack.com/en/core/StopWatch
- Arduino quickstart: https://docs.m5stack.com/en/arduino/stopwatch/program
- M5PM1/M5IOE1 guide: https://docs.m5stack.com/en/arduino/stopwatch/m5pm1&m5ioe1
- Structure files: https://github.com/m5stack/M5_Hardware/tree/master/Products/C152_StopWatch/Structures
- Schematic: https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1242/C152-SCH_Stopwatch_PRJ_Main_VA_20251201_2026_04_24_17_46_22.pdf
- Factory demo source: https://github.com/m5stack/M5StopWatch-UserDemo
- Libraries: https://github.com/m5stack/M5Unified · https://github.com/m5stack/M5GFX ·
  https://github.com/m5stack/M5PM1 · https://github.com/m5stack/M5IOE1
- Community guide (WorkOS init()): https://workos.com/init/badge/SKILL.md
- PPK2: https://www.nordicsemi.com/Products/Development-hardware/Power-Profiler-Kit-2
