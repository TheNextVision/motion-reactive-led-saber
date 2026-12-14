<div align="center">

# ⚔️ Lightsaber — SmoothSwing Firmware

**A high-fidelity, custom-built Lightsaber firmware for the ESP32.**

*Real-time sound, motion tracking and pixel-accurate blade effects — driven entirely by on-device
IMU data, mixed through I²S, and rendered on a 130-LED addressable blade.*

[![PlatformIO](https://img.shields.io/badge/PlatformIO-6.6.0-orange?style=flat-square&logo=platformio&logoColor=white)](https://platformio.org/)
[![Framework](https://img.shields.io/badge/Framework-Arduino-cyan?style=flat-square&logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![Board](https://img.shields.io/badge/Board-ESP32--DevKit--V1-8A2BE?style=flat-square&logo=espressif&logoColor=white)](https://docs.espressif.com/)
[![Language](https://img.shields.io/badge/Language-C%2B%2B-00599C?style=flat-square&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![License](https://img.shields.io/badge/License-All%20Rights%20Reserved-lightgrey?style=flat-square)](LICENSE)
[![Status](https://img.shields.io/badge/Status-Under%20Development-orange?style=flat-square)](docs/SD_CARD.md#-failure-modes)

</div>

---

## 📖 Overview

This project is a complete, from-scratch Lightsaber firmware built with **C++** and **PlatformIO**
for the **ESP32**. Rather than triggering discrete sound samples on button presses, the firmware
continuously samples an **MPU6500** 6-axis IMU and derives *continuous* sound and light behavior
from the actual movement of the hilt.

The result is a saber that **swings smoothly** — swing volume, hum ducking and blade brightness
scale fluidly with angular velocity rather than snapping between canned samples. Sound assets are
streamed on demand from a microSD card and mixed in real time through I²S to a **MAX98357A**
amplifier, while the blade is driven independently on its own FreeRTOS task so audio glitches
never stutter the LEDs.

> **⚠️ Work in progress.** Core subsystems are functional, but several effects and the profile
> system are still being refined. Known limitations are documented alongside the relevant
> settings in [docs/SD_CARD.md](docs/SD_CARD.md).

---

## ✨ Feature Highlights

<table>
<tr>
<td width="50%">

**⚔️ Blade & Effects**
- 130-LED WS2812B blade via `NeoPixelBus`
- Multi-step & single-step ignition animations
- Gaussian **pulse** idle effect with randomized parameters
- **Sparkle** effect with configurable super-sparkle chance
- Clash flash, blaster deflection, stab, lockup & tip-drag

</td>
<td width="50%">

**🔊 Audio Engine**
- 5-channel real-time I²S mixer (`idle`, `swing hi/lo`, `start/stop`, `special`)
- On-the-fly WAV header parsing & sample streaming from SD
- Ducking, fading and volume thresholds
- Hot-swappable **sound fonts** with announce clips
- Per-sound randomization to avoid repetition

</td>
</tr>
<tr>
<td width="50%">

**⚡ Motion Tracking**
- MPU6500 over I²C @ 400 kHz
- Continuous *SmoothSwing* volume from angular velocity
- Hysteresis swing, clash, stab & twist detection
- Forward-motion ignition gesture
- Ring-buffer smoothing for glitch-free readings

</td>
<td width="50%">

**🔋 Hardware & System**
- Buck-converter enable pin for true soft power-off
- Calibrated eFuse battery voltage measurement
- 4-tier button press handling (short → longest)
- EEPROM-persisted font selection
- Debug WLED status indicator

</td>
</tr>
</table>

---

## 📱 App Preview

Configure blade color, brightness, sound and profiles through the local Wi-Fi app.
These screenshots show the [offline simulator](tools/simulator.html) with sample fonts and
simulated battery/connection data — no powered-on saber is required. The illuminated blade
is a display preview; the real blade stays off during app mode.

<table>
<tr>
<th width="33%">Blade & color</th>
<th width="33%">Sound & volume</th>
<th width="33%">Profile library</th>
</tr>
<tr>
<td><a href="docs/images/app-blade.png"><img src="docs/images/app-blade.png" alt="Simulator blade view with hilt preview, color swatches and brightness control" width="260"></a></td>
<td><a href="docs/images/app-sound.png"><img src="docs/images/app-sound.png" alt="Simulator sound panel with soundfont selection and volume control" width="260"></a></td>
<td><a href="docs/images/app-profiles.png"><img src="docs/images/app-profiles.png" alt="Simulator profile library with search, sample profiles and profile creation actions" width="260"></a></td>
</tr>
</table>

Click an image for the full-resolution screenshot. See [App support](docs/APP_SUPPORT.md)
for connection instructions and simulator usage.

---

## 🏗️ Architecture

The firmware is split into four cooperating subsystems. All timing-critical work runs on FreeRTOS
tasks so that a slow SD-card read can never stall the blade.

```mermaid
flowchart LR
    IMU[MPU6500<br/>IMU] --> MC[motion]
    BTN[Button<br/>GPIO33] --> SYS[system]

    MC -->|thresholds| MIX[mixer_control]
    MC -->|angular vel| SW[swing]

    MIX --> AUD[audio<br/>I²S mixer]
    SW --> MIX
    SD[(microSD)] --> AUD

    MIX --> AMP[MAX98357A<br/>Amplifier]
    AUD --> AMP

    SW --> BC[blade_control]
    SW --> BE[blade_effects]
    MC --> LT[lockup_tipdrag]

    BC --> BLADE[Blade Task<br/>Core 0]
    BE --> BLADE
    BLADE --> PX[WS2812B ×130]
```

### 1. 🔊 Audio & Sound

| File | Responsibility |
| --- | --- |
| `audio.cpp` | Core WAV player. Parses RIFF headers, streams samples from the SD card in 1 KB blocks, and writes mixed PCM to the I²S DMA buffer. |
| `mixer_control.cpp` | The mixing brain. Combines all active channels with per-clip volume, handles idle fade-in/fade-out and hum ducking during swings. |
| `sound_selector.cpp` | Randomization layer — picks the next swing pair, clash, stab, blaster, hyswing, lockup or tip-drag sample while avoiding immediate repeats. |
| `sdcard.cpp` | Mounts the card, scans font folders, builds WAV paths, and loads/saves the `SaberConfig` profile. Also owns font switching and EEPROM persistence. |

### 2. ⚡ Motion Tracking (IMU)

| File | Responsibility |
| --- | --- |
| `imu.cpp` | MPU6500 setup, reading, and the twist / forward-motion gesture detectors. Also seeds the PRNG from live sensor noise. |
| `swing.cpp` | The *SmoothSwing* algorithm — maps angular velocity to swing volume, detects clash and stab, and manages hysteresis swings. |
| `SwingBuffer.cpp` | Ring buffer smoothing angular-velocity data over a configurable window. |
| `FloatBuffer.cpp` | Generic templated ring buffer used for filtering accelerometer and gyro streams. |

### 3. ⚔️ Blade & Effects

| File | Responsibility |
| --- | --- |
| `blade_control.cpp` | Owns the `NeoPixelBus` strip: color, brightness, ignition/retraction animation and pixel position rendering. |
| `blade_effects.cpp` | Pulse, sparkle, clash flash and blaster-deflection rendering on the blade. |
| `blade_idle.cpp` | Idle-hilt LED animation, driven by a Gaussian pulse model with randomized center and width. |
| `lockup_tipdrag.cpp` | Long-press lockup and tip-drag effects, including their release behaviour. |

### 4. 🔋 System & Controls

| File | Responsibility |
| --- | --- |
| `button_actions.cpp` | Debounced button state machine with four press tiers: short, medium, long, and longest. |
| `blaster.cpp` | Blaster-mode deflect effect and its sound trigger. |
| `battery.cpp` | eFuse-calibrated ADC voltage measurement, divider compensation and low-battery warning. |
| `system.cpp` | Power state machine — `turnSystemOn/Off`, `turnSaberOn/Off` and buck-converter gating. |
| `error.cpp` | Debug WLED status reporting and error-triggered safe shutdown. |

> Shared support code lives in `Vector.cpp` and `helper_math.cpp`; all pin definitions and the
> `SaberConfig` struct are centralized in `include/config.h`.

---

## 🎮 Controls

Everything is driven by a single button plus motion gestures. Press-duration thresholds come from
the `buttons` section of `config.json` (defaults: 500 / 1500 / 1600 ms).

### Button

| Action | Saber off | Saber on |
| --- | --- | --- |
| **Short press** (≤ 500 ms) | Ignite the saber | Blaster deflect (if `blaster_deflect` is enabled) |
| **Medium press** (500–1500 ms) | Power off the system | Retract the blade (system stays on) |
| **Long press** (1500–1600 ms) | — (reserved) | — (reserved) |
| **Hold > 1600 ms** | At **3 seconds**, start the Wi-Fi app (blade fully retracted) | **Lockup** while pointing up, **tip drag** while pointing down — ends when the button is released |

> While the blade is off (but the system on), a medium press cuts the power via the buck
> converter. If the firmware ever halts in a fatal boot error, holding the button still shuts
> the system down.

The Wi-Fi app is available at `http://192.168.4.1` after connecting to `LED-Saber-XXXXXX`.
The access-point password comes from your local secrets file; this repository
stores no credentials (see `docs/configuration.md`). It edits colors, volume, profile copies and font order. Wi-Fi stays open while a
device is connected; with no device it closes after three minutes, counted from the start or
from the last disconnect. A short press exits the app mode; unsaved changes are discarded. The
blade stays off until the session ends.

Open **[`tools/simulator.html`](tools/simulator.html)** directly in a browser to try the same UI
without an ESP. See **[App support](docs/APP_SUPPORT.md)** for architecture, storage, development
preview and hardware verification.

The app uses a portrait mobile layout with an upright hilt, color controls, brightness and bottom
navigation. An iOS Home Screen icon is served by the ESP; see [icon assets](docs/ICON_ASSETS.md).
The searchable sound library is populated from the SD card whenever app mode opens; every font
gets a base profile, with room for 32 custom variants. Settings also provide a five-minute,
password-protected OTA window for uploads from PlatformIO; see [OTA setup](docs/OTA.md).

### Motion gestures

| Gesture | State | Effect |
| --- | --- | --- |
| Swing / clash / stab | Saber on | Sounds and effects react automatically (smooth swing) |
| Forward motion | Saber off | Ignites the saber |
| Twist | Saber off | Next font |
| Twist while holding the button | Saber off | Previous font |

> The selected font is persisted to EEPROM and survives a power cycle.

---

## 📂 Repository Structure

```
.
├── platformio.ini            # PlatformIO project config (env, board, lib deps)
├── README.md
├── LICENSE                   # All rights reserved (viewing & evaluation only)
├── THIRD_PARTY_NOTICES.md    # Attribution for bundled & runtime dependencies
├── include/                  # Headers — shared declarations & configuration
│   ├── config.h              #   ★ All pin mappings + SaberConfig struct
│   ├── i2s_config.h          #   I²S driver & pin configuration
│   ├── audio.h               #   WAV header struct & mixer types
│   ├── sdcard.h              #   Font scanning, paths, profile load/save
│   ├── imu.h  swing.h        #   Motion sensing
│   ├── blade_control.h
│   ├── blade_effects.h
│   ├── blade_idle.h
│   ├── lockup_tipdrag.h
│   ├── button_actions.h
│   ├── blaster.h
│   ├── battery.h
│   ├── system.h
│   ├── error.h
│   ├── SwingBuffer.h
│   ├── FloatBuffer.h
│   ├── Vector.h
│   └── helper_math.h
├── src/                      # Implementation
│   ├── main.cpp              #   ★ Setup, main loop, blade task, button ISR
│   ├── audio.cpp
│   ├── mixer_control.cpp
│   ├── sound_selector.cpp
│   ├── sdcard.cpp
│   ├── imu.cpp
│   ├── swing.cpp
│   ├── SwingBuffer.cpp
│   ├── FloatBuffer.cpp
│   ├── blade_control.cpp
│   ├── blade_effects.cpp
│   ├── blade_idle.cpp
│   ├── lockup_tipdrag.cpp
│   ├── button_actions.cpp
│   ├── blaster.cpp
│   ├── battery.cpp
│   ├── system.cpp
│   ├── error.cpp
│   ├── Vector.cpp
│   └── helper_math.cpp
├── lib/
│   └── invensense-imu-main/  # Vendored MPU6500 driver (bfs::Mpu6500)
├── docs/
│   └── SD_CARD.md            # ★ SD card layout, config reference, troubleshooting
├── test/                     # PlatformIO test target
└── .pio/                     # Build artifacts (git-ignored)
```

---

## 🛠️ Build & Flash

### Prerequisites

- [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation.html) — `pio` CLI or the
  PlatformIO VS Code extension
- A **DOIT ESP32 DEVKIT V1** (or any ESP32 board with sufficient GPIO)
- Wired over USB for flashing

### Clone & build

```bash
git clone https://github.com/TheNextVision/motion-reactive-led-saber.git
cd motion-reactive-led-saber
```

### Using the CLI

```bash
# Compile the firmware
pio run

# Upload to the connected board
pio run --target upload

# Open the serial monitor (115200 baud)
pio device monitor
```

### Using VS Code

1. Open the project folder — PlatformIO will detect `platformio.ini` automatically.
2. Click the **→** arrow in the PlatformIO toolbar to build, or use
   **PlatformIO → Upload**.
3. Use **PlatformIO → Monitor** to attach to the serial port.

### Clean rebuild

```bash
pio run --target clean && pio run
```

---

## ⚙️ Hardware Reference

| Component | Interface | GPIO |
| --- | --- | --- |
| Blade LEDs (WS2812B ×130) | RMT / one-wire | `15` |
| Debug WLED | One-wire | `21` |
| I²C (MPU6500) | SDA / SCL | `16` / `17` |
| I²S (MAX98357A) | WS / DOUT / SCK | `26` / `25` / `27` |
| microSD | MOSI / MISO / SCK / CS | `23` / `19` / `18` / `5` |
| Button | Input (pull-up) | `33` |
| Button LED | Output | `32` |
| Buck `ENABLE` | Output | `14` |
| Battery ADC | ADC2_CH4 (only while Wi-Fi is off) | `13` |

> All mappings are defined in `include/config.h` — adjust them there to match your build.

### Debug WLED Status Codes

The single debug LED (GPIO 21) doubles as a boot/runtime fault indicator. A solid color means the
listed condition — in the fatal cases the firmware halts and only a button-press shutdown escapes:

| Color | Meaning | Trigger |
| --- | --- | --- |
| 🟥 Solid red | Blade task stack almost overflowing | Stack high-water mark below 500 bytes |
| 🟧 Solid orange | SD card initialization failed | `SD.begin()` — fatal, see [SD_CARD.md](docs/SD_CARD.md) |
| 🟦 Solid blue | IMU initialization failed | `imu.Begin()` |
| 🟪 Solid purple | IMU sample rate divider (SRD) configuration failed | `imu.ConfigSrd()` |
| ⬛ Off | Normal operation | Explicitly cleared at shutdown |

> The status codes are defined in `include/config.h` and driven from the error paths in
> `src/error.cpp`, `src/blade_control.cpp`, `src/imu.cpp` and `src/sdcard.cpp`. Separately from
> this LED, the **button LED** blinks to signal a non-fatal condition such as a low battery.

---

## 🎛️ Configuration

Behaviour is driven by the `SaberConfig` struct, loaded from the SD card at boot. It groups tunable
settings under `timing`, `sound`, `blade`, `buttons`, `motion`, `effects`, `filters` and
`battery`. Every threshold — swing sensitivity, clash acceleration, clash dead time, hum ducking
depth, brightness, pulse shape — is configurable without recompiling.

Sound fonts are discovered by scanning the SD card, and the selected font index is persisted to
EEPROM so your choice survives a power cycle.

> 📗 **Building an SD card?** See **[docs/SD_CARD.md](docs/SD_CARD.md)** for the full folder layout,
> the mandatory filenames, WAV format requirements, an annotated `config.json` reference, and
> troubleshooting.

---

## 📄 License

Copyright (c) 2026 TheNextVision. All rights reserved.

This repository is provided for viewing and technical evaluation only — see
[LICENSE](LICENSE). Bundled and runtime dependencies keep their own licenses; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the full list and attribution details.

> 🔊 **No audio ships with this repository.** The repository license covers the firmware source
> code only. Sound assets are supplied by you on the SD card — see
> [docs/SD_CARD.md](docs/SD_CARD.md) for the expected layout.

---

<div align="center">

**Made with ⚔️, 🔊 and a lot of ⚡**

</div>
