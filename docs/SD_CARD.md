# 🗂️ SD Card Layout

Everything the saber plays, and everything you can tune about it, lives on the microSD card.
No sound assets are compiled into the firmware — the card is the entire content library.

This document is the reference for how to build a valid card, what each folder is for, which
filenames are mandatory, and what happens when something is missing.

---

## 📁 Directory Structure

The firmware looks for a folder called `lightsaber` **in the root of the card**
(`DEFAULT_PATH = "/lightsaber"` in `src/sdcard.cpp`). The name is hardcoded and case-sensitive.

```
/lightsaber/
├── 01_ahsoka/
│   ├── config.json          ← profile, loaded for THIS font
│   ├── Blaster/             blaster1.wav, blaster2.wav, ...
│   ├── Clash/               clash1.wav, clash2.wav, ...
│   ├── Drag/                tipdrag1.wav, ...
│   ├── Font/                font.wav
│   ├── Hyswing/             hyswing1.wav, ...
│   ├── Idle/                idle.wav
│   ├── In/                  poweroff.wav
│   ├── Lockup/              lockup1.wav, ...
│   ├── Out/                 poweron.wav
│   ├── Stab/                stab1.wav, ...
│   └── Swing/               SW01_H.wav, SW01_L.wav, SW02_H.wav, ...
├── 02_sidious/
├── 03_maul/
└── ... up to 10_smooth-jedi/
```

> **📄 About the `config.json` in the card root**
> A `config.json` placed directly in `/lightsaber/` is **never read by the firmware**. The profile
> is always loaded from *inside the selected font folder* (`/lightsaber/<font>/config.json`).
> Keeping a copy in the root is a perfectly good way to maintain a **template** — copy it into a
> new font folder, edit, done. Just be aware it has no effect until copied.

---

## 📁 Folder Reference

| Folder | Filename rule | Count | Purpose |
| --- | --- | --- | --- |
| `Idle` | **Fixed:** `idle.wav` | 1 | Hum loop. Loops continuously while the blade is lit. |
| `Out` | **Fixed:** `poweron.wav` | 1 | Played when the blade ignites / extends. |
| `In` | **Fixed:** `poweroff.wav` | 1 | Played when the blade retracts. |
| `Font` | **Fixed:** `font.wav` | 1 | Announce clip naming the current font. |
| `Swing` | **Suffix:** `*_H.wav` + `*_L.wav` | 0–∞ **pairs** | Continuous swing sound, crossfaded by angular velocity. |
| `Hyswing` | Any `*.wav` | 0–∞ | Sharp, high-velocity swing accents. |
| `Blaster` | Any `*.wav` | 0–∞ | Blaster-mode deflect sound. |
| `Clash` | Any `*.wav` | 0–∞ | Blade-on-blade clash. |
| `Stab` | Any `*.wav` | 0–∞ | Blade thrust into an object. |
| `Lockup` | Any `*.wav` | 0–∞ | Blade locked against an object. |
| `Drag` | Any `*.wav` | 0–∞ | Blade tip dragged along a surface. |

### ⚠️ `In` and `Out` are named after the blade, not the power state

This trips up almost everyone:

| Folder | Actually contains |
| --- | --- |
| `Out/` | **Power ON** — the blade extending out (`poweron.wav`) |
| `In/` | **Power OFF** — the blade retracting in (`poweroff.wav`) |

```cpp
static const char *PATH_POWERON  = "/Out/poweron.wav";   // out = blade out
static const char *PATH_POWEROFF = "/In/poweroff.wav";   // in  = blade in
```

The folder describes the *blade position*, not the electrical transition. Don't swap them.

### 🎚️ Swing pairs must be balanced

`Swing` is the only folder with a naming rule. High and low files are collected into two separate
lists and each is sorted independently, then paired by **index**:

```cpp
if (name.endsWith("_H.wav"))      swingHighFiles.push_back(...);
else if (name.endsWith("_L.wav")) swingLowFiles.push_back(...);
std::sort(swingHighFiles.begin(), swingHighFiles.end());
std::sort(swingLowFiles.begin(),  swingLowFiles.end());
```

So `SW01_H.wav` plays together with `SW01_L.wav` **only because they sort to the same position**.
Pair by using a shared zero-padded numeric stem:

```
SW01_H.wav  ↔  SW01_L.wav     ✅ sorts to index 0 for both
SW02_H.wav  ↔  SW02_L.wav     ✅
SW1_H.wav   ↔  SW02_L.wav     ❌ "SW1" and "SW02" sort differently
```

Keep the stems identical and zero-padded. An unbalanced count (3 high, 2 low) is not an error —
the extra file is simply never used, and out-of-range indices fall back to pair 0.

---

## 🔢 Font Ordering

**Font folders are not sorted by the firmware.** `scanFonts()` collects subdirectories in raw
directory-iteration order; the only `std::sort` calls in `sdcard.cpp` are for swing pairs. The
`01_`, `02_` prefixes are therefore a **human convention**, not something the code parses.

On FAT this usually coincides with creation order, so the numbering *appears* to work. To be safe,
**create your font folders in the order you want them cycled**, and keep the numeric prefixes
consistent as a visual aid.

The selected index is stored in EEPROM register 0 and restored at boot. If that folder later
disappears, `setCurrentFont()` detects the out-of-range index and falls back to font 0.

---

## 🔊 WAV Format Requirements

Enforced by `validWavData()` in `src/audio.cpp`. Files failing any check are rejected at load.

| Property | Requirement |
| --- | --- |
| Container | RIFF / WAVE |
| Codec | **Uncompressed PCM only** (`FormatID == 1`) — no MP3, no ADPCM, no float |
| Channels | **Stereo only** (2 channels) |
| Bit depth | **16 bit only** (8/24/32 rejected) |
| Sample rate | **Exactly 22 050 Hz** (44.1 kHz or anything else is rejected) |

The firmware mixes at a fixed 22 050 Hz — see `WAV_SAMPLE_RATE` in `include/config.h` — so any other
rate would play at the wrong speed. Extra metadata chunks (LIST/INFO/…) are fine: the `data` chunk is
located by scanning the RIFF chunk list (`findDataChunk()` in `src/audio.cpp`), not by assuming a
fixed 44-byte header.

---

## ⚙️ `config.json` Reference

One `config.json` per font folder, loaded on every font switch. **Every key is optional** — any
key you omit falls back to a built-in default, so a partial config is valid. The two empty
objects in the Ahsoka profile (`"buttons": {}`, `"filters": {}`) are harmless no-ops.

```jsonc
{
  "profile_name": "Ahsoka Tano",      // Display name for this font

  "timing": {
    "startup_time": 320,              // ms for the blade to fully illuminate
    "startup_firststep_time": 50,     // ms for the first ignition step
    "startup_firststep_progress_target": 0.1,
    "delay_between_steps": 150,
    "idle_fadein_time": 1100,
    "stop_time": 800,                 // ms for the blade to fully extinguish
    "idle_fadeout_time": 500,
    "clash_dead_time": 500,           // ms before another clash may trigger
    "stab_dead_time": 300,
    "swing_change_dead_time": 500,    // min gap between detected swings
    "hyswing_dead_time": 1000,
    "twist_dead_time": 1500,
    "ignition_dead_time": 500
  },

  "sound": {
    "global_volume": 0.7,             // master multiplier on ALL output
    "idle_volume": 0.2,               // hum loop level
    "idle_startup_volume": 0.0,       // hum level the moment you ignite (ramps to idle_volume)
    "hl_swing_volume": 1.0,
    "special_volume": 0.4,            // BASE level for all special sounds
    "hyswing_volume": 1.0,            // ┐
    "blaster_volume": 1.3,            // │ each multiplied by special_volume
    "clash_volume": 1.25,             // │ e.g. blaster 1.3 × 0.4 = 0.52 actual
    "stab_volume": 1.0,               // │
    "lockup_volume": 1.5,             // │
    "tipdrag_volume": 1.5,            // │
    "announce_font_volume": 2,        // ┘
    "volume_threshold": 0.01,         // below this, no swing sound is emitted
    "max_hum_ducking": 0.75           // hum never drops below (1 - 0.75) = 0.25
  },

  "blade": {
    "color": { "r": 255, "g": 255, "b": 255 },
    "brightness": 200,
    // Pulse effect — Gaussian model, randomized per cycle
    "pulse_min_brightness": 200,
    "pulse_max_brightness": 255,
    "pulse_interval": 5,              // ms between recomputations
    "pulse_mu": 400,                  // centre of the Gaussian, in ms
    "pulse_mu_max_variation": 200,    // random ± jitter on the centre
    "pulse_sigma": 32,                // width; 68% of values fall within ±sigma
    "pulse_sigma_max_variation": 15,
    // Sparkle effect
    "sparkle_min_brightness": 50,
    "sparkle_max_brightness": 255,
    "sparkle_chance": 80,             // % chance a pixel sparkles
    "super_sparkle_chance": 5,         // % chance it's a bright white flash
    "sparkle_interval": 100
  },

  "buttons": {                        // press thresholds in ms
    "short_press": 500,               // ignites / blaster deflect
    "medium_press": 1500,             // turns off / shuts system down
    "long_press": 1600                // lockup + tip-drag
  },

  "motion": {
    "twist_threshold": 1000,          // °/s around the blade axis
    "swing_threshold": 0.05,          // rad/s floor for a swing to register
    "hyswing_threshold": 700,         // °/s
    "clash_threshold": 45,            // m/s²
    "stab_threshold": 30,             // m/s²
    "forward_motion_threshold": 16,   // m/s² — the "push forward to ignite" gesture
    "smooth_swing_sensitivity": 720,  // °/s at which swing reaches full volume
    "swing_strength_exponent": 1.7,   // >1 = more linear response
    "same_swing_dir_threshold": 0.0,  // direction-change similarity; effect disabled for now (see below)
    "min_pitch_boundary": 10,         // degrees
    "max_pitch_boundary": 60,
    "transition1_angle": 45,          // ⚠ see note below
    "transition2_angle": 150
  },

  "effects": {
    "idle_effect": 1,                 // 0 = off, 1 = pulse
    "smooth_swing": true,
    "clash_flash": true,
    "blaster_deflect": true,
    "blaster_radius": 20,             // pixels
    "clash_radius": 50,               // pixels
    "stab_enable": false,             // ⚠ default false
    "hyswing_enable": false,          // ⚠ default false
    "ignition_2step": false           // two-stage ignition animation
  },

  "filters": {
    "swing_buffer_size": 5,           // ring-buffer depth, angular velocity
    "angular_vel_buffer_size": 6
  },

  "battery": {
    "warning_voltage": 3.5            // per-cell volts; LED blinks below this
  }
}
```

### ⚠️ Angles that aren't angles

Most motion thresholds are given in **degrees** and converted internally via `* degToRad`. But the
two transition angles are treated differently:

```cpp
config.motion.half_transition1_angle = (doc["motion"]["transition1_angle"] | 45.0f) / 2 * degToRad;
config.motion.half_transition2_angle = (doc["motion"]["transition2_angle"] | 150.0f) / 2 * degToRad;
```

Note the key names differ from the struct field names — you write `transition1_angle`, not
`half_transition1_angle` — and the value is **halved** for you. So `"transition1_angle": 45`
yields a half-angle of 22.5°. Write the full angle; don't pre-divide.

### ⚠️ Effects that are off by default

`stab_enable` and `hyswing_enable` both default to **`false`**. The Ahsoka profile omits both, so
its `Stab/` and `Hyswing/` folders are scanned and loaded but **never played**. Add them explicitly
to activate those effects:

```json
"effects": { "idle_effect": 1, "stab_enable": true, "hyswing_enable": true }
```

The direction-change reattack (`same_swing_dir_threshold`) is **currently disabled**: the branch
never fires, so the key has no effect and is kept for a future rework. A mid-swing reattack (new
swing when the swing direction reverses without the swing strength dropping below
`swing_threshold`) was field-tested and withdrawn: switching the swing WAV files on the SD card
while they are playing causes audible micro-glitches, and a reattack that keeps the old sound
pair feels arbitrary. It needs sound pair precaching or a faster SD interface first - see the
"FUTURE WORK" block in `calculateSwingWeights()` (`src/swing.cpp`) and tracking item [8].

### ⚠️ The 2 KB JSON buffer

`loadConfig()` allocates `StaticJsonDocument<2048>`. ArduinoJson's pool overhead per key/value pair
exceeds the raw text size, so **a config of roughly 2 KB is at or beyond capacity**. If a profile
fails to load you will see a `NoMemory` deserialization error on the serial monitor. Either trim
the file to the keys you actually need (everything omitted falls back to a default) or raise the
buffer to `StaticJsonDocument<4096>` in `src/sdcard.cpp`.

---

## 🚨 Failure Modes

| Symptom | Cause | Severity |
| --- | --- | --- |
| Debug WLED **solid orange**, boot hangs, dots on serial | `SD.begin()` failed — no card, bad card, or wrong CS pin | **Fatal.** Infinite loop; only the button-press shutdown escapes it. |
| Debug WLED **solid orange** on a card that used to work | Card incompatible with the 20 MHz SD SPI clock (set in `sdCardInit()`, `src/sdcard.cpp`) | **Fatal.** Same loop — lower the clock to 10 MHz in the `SD.begin()` call |
| `[Config] Datei konnte nicht geöffnet werden.` + endless loop | No `config.json` in the font folder | **Fatal.** Infinite loop; only the button-press shutdown escapes it. |
| `[Config] Fehler beim Parsen…` / `NoMemory` + endless loop | Malformed JSON, or the 2 KB buffer overflowed | **Fatal.** Infinite loop; only the button-press shutdown escapes it. |
| `Error loading wav file: …` | Fixed-name file missing, or WAV fails format validation | Non-fatal — that channel stays silent |
| `Swing-Ordner nicht gefunden!` etc. | Effect folder missing | Non-fatal — that effect has no audio |
| No swing sound, all else fine | `_H`/`_L` suffixes missing, or stems don't sort together | See [Swing pairs](#-swing-pairs-must-be-balanced) |
| Stab / hyswing never trigger | `stab_enable` / `hyswing_enable` are `false` | See [Effects](#-effects-that-are-off-by-default) |
| Fonts in the wrong order | Directory iteration order, not sorted | See [Font Ordering](#-font-ordering) |

**Two failures are fatal**: the SD card failing to mount, and a font's `config.json` failing to
open or parse (endless loop, see above). Everything else degrades gracefully to silence for the
affected channel. The firmware will not crash on a malformed card.

> Serial diagnostics are gated behind `constexpr bool outputSerial = false;` in `include/config.h`.
> Flip it to `true` and rebuild to see all of the above in real time.

---

## ✅ Creating a New Font

1. **Copy an existing font folder** as a starting point — e.g. `cp -r /lightsaber/01_ahsoka /lightsaber/11_myfont`.
2. **Replace the WAVs** in every subfolder, keeping `idle.wav`, `poweron.wav`, `poweroff.wav` and `font.wav` named exactly.
3. **Write the `Swing` folder as balanced `_H`/`_L` pairs** sharing a zero-padded stem.
4. **Copy the root `config.json` template into the new folder** and edit it.
5. **Set `effects.stab_enable` / `hyswing_enable`** to `true` if you're adding Stab or Hyswing sounds.
6. **Create the folder last**, after its contents, so it lands at the end of the cycle.
7. Reboot and **twist the hilt** to cycle to it — hold the button while twisting to go backwards.

---

<div align="center">

*[← Back to main README](../README.md)*

</div>
