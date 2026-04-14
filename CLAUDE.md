# CLAUDE.md

Guidance for Claude Code when working in this repository.

---

## Build & Flash

```bash
pio run                                          # Build only
pio run --target upload                          # Build + flash (921600 baud)
pio device monitor                               # Serial monitor at 115200 baud
pio run --target upload && pio device monitor    # Flash then monitor
```

PlatformIO VS Code shortcuts: `Ctrl+Alt+B` build · `Ctrl+Alt+U` upload · `Ctrl+Alt+S` monitor.

There are no automated tests — verification is done via serial monitor output and live device interaction.

---

## Project Structure

```
CarLights.ino   # Main sketch: setup, loop, web handlers, lock FSM
config.h        # Pins, LED counts, enums, structs, DEFAULT_SETTINGS
effects.h       # All LED rendering: CCT→RGB, transition & continuous effects
webui.h         # Web UI (HTML_PAGE) + debug page (HTML_DEBUG) as PROGMEM strings
src/main.cpp    # PlatformIO shim — only #includes CarLights.ino
platformio.ini  # Board: esp32dev · lib: Adafruit NeoPixel ^1.12.0
```

> **Edit `CarLights.ino`, `config.h`, `effects.h`, or `webui.h` — never `src/main.cpp`.**

---

## Architecture

### Main loop (~5 ms / ~200 Hz)

| Step | Function | Notes |
|------|----------|-------|
| 1 | Lock pulse read | Read & reset ISR counter every tick; update `lastLockPulseMs` |
| 2 | `handleLockState()` | Lock/Unlock FSM |
| 3 | `server.handleClient()` | HTTP requests |
| 4 | `readInteriorLight()` | Analog sensor, 150 ms debounce |
| 5 | `handleButton()` | Short/long press on GPIO 34 |
| 6 | `updateStripTargets()` | Compute `dashShouldBeOn` / `underShouldBeOn`, start `AnimState` |
| 7 | `updateLEDs()` | Run animations + continuous effects, call `strip.show()` |
| 8 | NVS save | Delayed 2 s after last `markDirty()` |

When `lockFsmState == LOCK_FSM_LOCKED` the loop short-circuits at step 2 and runs at 20 Hz to save power.

---

### Lock FSM

```
IDLE ──(locked)──► WAIT_RELAY_OFF ──(2s)──► LOCKED ──(unlocked)──► WAIT_RESTORE ──(2s)──► IDLE
```

- **Lock trigger:** `locked_car = true` when a pulse was seen on `LOCK_DIODE_INPUT_PIN` within the last `LOCK_PULSE_TIMEOUT_MS` (4 200 ms).
- **ISR debounce:** 50 ms minimum between counted pulses — filters ADC crosstalk from GPIO 32/33 (same ADC1 block). Real lock-diode pulses are ≥ 200 ms apart.
- **Pulse pattern:** initial burst ~4–5 pulses/s on lock, then ~1 pulse/2 s while armed. Pulses stop on unlock → timeout → `locked_car = false`.
- **On lock:** `dashMode → DASH_OFF` → 2 s → relay LOW + WiFi OFF + CPU 80 MHz.
- **On unlock:** CPU 240 MHz → relay HIGH → WiFi AP + web server restart → 2 s → restore `dashMode`.

---

### LED Rendering Pipeline (`effects.h`)

- **`getTargetColor()`** — resolves RGB or CCT (Kelvin → RGB approximation) then scales by brightness.
- **`applyTransition()`** — 5 effects (Instant, Linear, FromCenter, FromEdges, Wave) on a `0.0–1.0` progress float; supports `mirroredCenter` for the dashboard strip.
- **`applyBreathing()` / `applyRainbow()` / `applySolidHue()`** — continuous effects driven by `millis()`.

### Dashboard Strip Layout

140 LEDs (`DASH_CENTER = 70`), both halves originate from the center connector.
Indices 0–69 are physically reversed (0 = center-left, 69 = far left).
The `mirroredCenter = true` flag compensates: spatial effects compute `physPos = centerIdx - 1 - i` for `i < centerIdx`.

---

### Persistence

`Preferences` (ESP32 NVS), namespace `carlights`.

| Key | Content |
|-----|---------|
| `cfg` | `LightSettings` struct bytes |
| `pCnt` | Profile count (int) |
| `p0`…`p7` | `Profile` struct bytes |

Writes are batched: `markDirty()` sets a flag, actual NVS write happens 2 s later.

> Changing `LightSettings` struct layout silently invalidates saved settings on next boot (size mismatch in `loadSettings()`).

---

### WiFi / Web UI

- Soft AP: `CarLights` / `carlights123` · `192.168.4.1` · `carlights.local` (mDNS)
- `webui.h` contains two PROGMEM strings: `HTML_PAGE` (main UI) and `HTML_DEBUG` (debug console).

#### REST API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/` | GET | Main web UI |
| `/debug` | GET | Debug console (live 1 s refresh) |
| `/api/status` | GET | Full settings + profiles JSON |
| `/api/set` | GET | Update settings (query params) |
| `/api/preview` | GET | Re-trigger transition animation |
| `/api/debug` | GET | Live system diagnostics JSON |
| `/api/profile/save` | GET | Save named profile |
| `/api/profile/load` | GET | Load named profile |
| `/api/profile/delete` | GET | Delete named profile |

`/api/debug` returns: uptime, CPU MHz, free heap, WiFi clients, lock state + FSM, ms since last pulse, raw GPIO readings (ADC/digital), LED strip states + animation progress, current settings.

---

## Key Constants (`config.h`)

| Symbol | Value | Purpose |
|--------|-------|---------|
| `NUM_LEDS_DASH` | 140 | Dashboard strip LED count |
| `NUM_LEDS_UNDER` | 40 | Underglow strip LED count |
| `DASH_CENTER` | 70 | Midpoint for mirrored effects |
| `INTERIOR_THRESHOLD` | 2000 | ADC threshold (0–4095) for interior light |
| `LOCK_PULSE_TIMEOUT_MS` | 4200 | Ms of silence before car is considered unlocked |
| `MAX_PROFILES` | 8 | Maximum saved profiles |
| `PROFILE_NAME_MAX` | 24 | Max profile name length (bytes incl. null) |

---

## GPIO Map

| GPIO | Direction | Function |
|------|-----------|----------|
| 4 | Output | WS2812 data — underglow strip |
| 5 | Output | WS2812 data — dashboard strip |
| 22 | Output | LED converter relay (HIGH = on) |
| 32 | Input (ADC) | Interior light sensor |
| 33 | Input (ADC) | Rear/back light sensor (reserved) |
| 34 | Input | Console button (input-only, external pull-down) |
| 35 | Input + IRQ | Lock diode input — rising-edge ISR (input-only, external pull-down) |

> GPIO 34 and 35 are input-only — no internal pull-up/down. External resistors required.

---

## Notes

- Serial log messages and comments are in Slovak/Czech — intentional.
- `test_loop()` in `CarLights.ino` is a debug helper; swap it into `loop()` to diagnose lock pulses and raw ADC values via serial monitor.
- The `/debug` web page provides the same diagnostics over WiFi with 1 s auto-refresh.

---

## Planned Features

> Strips / zones not yet wired or implemented. Listed here to guide future expansion.

### Underglow (exterior)
- Full underbody LED strip around the car perimeter.
- Controlled independently from the dashboard strip.
- Planned effects: static color, breathing, color cycle, reactive to music/RPM.
- Should respect the lock FSM — off when locked, restore on unlock.

### Rear Passenger Footwell Lighting
- WS2812 strip mounted under the front seats facing rearward.
- Separate brightness and color from the dashboard strip.
- Planned: AUTO mode synced with interior light sensor (same as dashboard).
- New `LightSettings` fields needed: `rearFootBrightness`, `rearFootOn`.

### Dome / Ceiling Lighting
- Strip running along the headliner or A/B/C pillars.
- Intended as ambient fill light, lower default brightness than dashboard.
- Could be wired to the existing interior light sensor signal for AUTO mode.
- Requires a new data pin and `NUM_LEDS_DOME` constant in `config.h`.

### Per-Zone Effect Independence
- Each zone (dash, under, footwell, dome) should support its own `continuousEffect` and `transitionEffect`.
- `LightSettings` struct will need per-zone sub-structs — **NVS blob format will change**, old saves discarded.
