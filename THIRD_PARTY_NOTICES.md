# Third-Party Notices

This project bundles or depends on the following third-party software. Each component
remains under its own license; none are covered by this project's license.

---

## Bundled

### InvenSense MPU6500 Driver

- **Location:** [`lib/invensense-imu-main`](lib/invensense-imu-main)
- **Upstream:** [Bolder Flight Systems — MPU6500 library](https://github.com/bolderflight/MPU6500)
- **License:** MIT — full text in [`lib/invensense-imu-main/LICENSE.md`](lib/invensense-imu-main/LICENSE.md)
- **Copyright:** © 2022 Bolder Flight Systems Inc

Vendored directly into the repository. The upstream copyright notice and permission notice
are preserved at the path above, as required by the MIT license.

**Only `lib/invensense-imu-main/src/` is versioned.** The upstream `docs/` and `examples/`
subfolders are excluded via `.gitignore` — they contain roughly 14 MB of vendor datasheets and
application notes (AK8963C, AK8975, MPU-9250, …) plus unused sample sketches, none of which
participate in the build. A fresh clone can restore the complete upstream library by cloning
Bolder Flight Systems' MPU6500 repository into `lib/`.

---

## Runtime Dependencies

Resolved automatically by PlatformIO from `platformio.ini` (`lib_deps`); not stored in this
repository.

| Library | Version | License | Project |
| --- | --- | --- | --- |
| [NeoPixelBus](https://github.com/Makuna/NeoPixelBus) | ^2.8.4 | MIT | [makuna](https://github.com/Makuna) |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | 6.21.2 | MIT | [bblanchon](https://github.com/bblanchon) |
| [arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets) | 2.7.2 | LGPL-2.1 | [Links2004](https://github.com/Links2004) |

> **Note on the ArduinoJson pin.** Version 6.21.2 is deliberately held below the current 7.x
> release. `StaticJsonDocument` is deprecated in 7.x and emits a compile-time warning; the
> project still uses `StaticJsonDocument` in `src/sdcard.cpp`, so the older major version is
> required. See the pinned-platform rationale in `platformio.ini` as well.

---

## Platform

The firmware targets the **ESP32** and is built with the **ESP32 Arduino core**
(`platform = espressif32@6.6.0`), which is licensed under the Apache License 2.0.

The upstream pin is likewise deliberate: PlatformIO resolves 6.13+ to Arduino 3.x (IDF 5.x),
whose ADC driver conflicts with the legacy `driver/i2s.h` API this code targets. The full
reasoning is documented in a comment at the top of `platformio.ini`.

---

## Audio Assets

**No audio files are distributed with this repository.** All sound assets (`.wav`) are
expected on the user's own SD card, as described in [`docs/SD_CARD.md`](docs/SD_CARD.md).

Sound packs for this project are typically derived from or inspired by protected film and
television properties. Anyone assembling a sound set for their own build is responsible for
ensuring they hold the necessary rights to that material. The repository license above covers the
**firmware source code only** — it grants no rights to any audio content.

---

## Fonts

The project bundles no custom fonts. The web app uses the device's available system fonts;
source files use the editor or terminal's font.
