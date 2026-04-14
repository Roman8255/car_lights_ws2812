# CarLights — ESP32 WS2812 Car LED Controller

> WiFi-controlled WS2812B LED lighting system for car interior and underglow, built on ESP32.
> Control everything from a mobile-friendly web UI — no app required.

---

## Features

| Feature | Details |
|---------|---------|
| **Dashboard strip** | OFF / ON / AUTO mode — AUTO dims when the interior light is detected |
| **Underglow strip** | Independent on/off |
| **Color modes** | Full RGB picker or warm-to-cool white (CCT 1 800 K – 7 600 K) |
| **Brightness** | Separate ambient and interior-light brightness levels |
| **Transition effects** | Instant · Linear · From Center · From Edges · Wave |
| **Continuous effects** | None · Breathing · Rainbow · Color Cycle |
| **Profiles** | Save / load / delete up to 8 named presets |
| **Physical button** | Short press → cycle Dash mode · Long press → cycle profiles |
| **Door lock detection** | ISR on lock-diode input, 50 ms debounce, timeout-based state |
| **Auto power-save** | Relay + WiFi off, CPU 80 MHz when locked; full restore on unlock |
| **Debug console** | Live system diagnostics at `/debug` — GPIO values, lock state, heap, uptime |
| **Persistent settings** | NVS flash — survives reboots and power cuts |
| **mDNS** | Reachable at `http://carlights.local` |

---

## Hardware

### Bill of Materials

| Component | Details |
|-----------|---------|
| MCU | ESP32 DevKit (any 38-pin variant) |
| LED strips | WS2812B / NeoPixel-compatible |
| Power | 12 V → 5 V DC-DC converter, controlled via relay |
| Relay module | LOW-active, connected to GPIO 22 |

### GPIO Map

| GPIO | Direction | Function |
|------|-----------|---------|
| 5 | Output | WS2812B data — dashboard strip (140 LEDs) |
| 4 | Output | WS2812B data — underglow strip (40 LEDs) |
| 22 | Output | LED converter relay — HIGH = on |
| 32 | Input (ADC) | Interior light sensor |
| 33 | Input (ADC) | Rear light sensor (reserved) |
| 34 | Input | Console button — input-only, external pull-down |
| 35 | Input + IRQ | Door lock diode — rising-edge ISR, input-only, external pull-down |

### Wiring Diagram

```
ESP32
 ├── GPIO 5  ──► Dashboard WS2812B DIN
 ├── GPIO 4  ──► Underglow WS2812B DIN
 ├── GPIO 22 ──► Relay IN  (relay output powers the 12 V→5 V converter)
 ├── GPIO 32 ◄── Interior light signal (analog, active-low)
 ├── GPIO 33 ◄── Rear light signal (analog, reserved)
 ├── GPIO 34 ◄── Console button
 └── GPIO 35 ◄── Lock diode (pulsed signal from door-lock module)
```

> GPIO 34 and 35 are input-only on ESP32 — they have no internal pull resistors.
> Always add external pull-down resistors (e.g. 10 kΩ to GND).

---

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) — VS Code extension or CLI
- USB cable to ESP32

### Build & Flash

```bash
git clone https://github.com/romanbednarik/car_lights_ws2812.git
cd car_lights_ws2812

pio run                   # build only
pio run --target upload   # build + flash
pio device monitor        # open serial monitor (115200 baud)
```

VS Code shortcuts: `Ctrl+Alt+B` build · `Ctrl+Alt+U` upload · `Ctrl+Alt+S` monitor.

---

## WiFi & Web UI

After first boot the ESP32 creates a soft Access Point:

| | |
|---|---|
| **SSID** | `CarLights` |
| **Password** | `carlights123` |
| **IP** | `http://192.168.4.1` |
| **mDNS** | `http://carlights.local` |

The web UI is a single-page dark-themed app served directly from flash — no external assets, no internet required. Works on any modern mobile or desktop browser.

---

## Effects Reference

### Transition effects (play when a strip turns on or off)

| ID | Name | Description |
|----|------|-------------|
| 0 | Instant | No animation |
| 1 | Linear | Smooth fade |
| 2 | From Center | Light spreads outward from the strip midpoint |
| 3 | From Edges | Light closes inward from both ends |
| 4 | Wave | Color sweeps from left to right |

### Continuous effects (loop while a strip is on)

| ID | Name | Description |
|----|------|-------------|
| 0 | None | Static solid color |
| 1 | Breathing | Sine-wave brightness pulse |
| 2 | Rainbow | Hue cycles across the full strip length |
| 3 | Color Cycle | All LEDs step through the color spectrum together |

---

## CCT Mode

When CCT mode is active the color is derived from a Kelvin temperature instead of RGB:

| Temperature | Appearance |
|-------------|-----------|
| 1 800 K | Warm candlelight |
| 3 000 K | Warm white |
| 4 500 K | Neutral white |
| 6 500 K | Daylight |
| 7 600 K | Cool blue-white |

---

## Lock Behavior

The door-lock diode input (GPIO 35) drives the entire lock state machine:

- **Locking:** the diode flashes ~4–5 times/s, then settles to ~1 pulse every 2 s while armed.
- **Unlocking:** pulses stop completely.
- **Software response on lock:** LEDs off → 2 s delay → relay LOW (converter off) + WiFi off + CPU 80 MHz.
- **Software response on unlock:** CPU 240 MHz → relay HIGH → WiFi AP + web server restart → 2 s delay → LEDs restored to previous mode.

The 50 ms ISR debounce prevents false triggers from ADC noise on adjacent GPIO pins. The timeout is 4 200 ms (> 2× the 2 s pulse interval) so a single missed pulse does not cause a false unlock.

---

## REST API

All endpoints use `HTTP GET`. Parameters are passed as query strings.

| Endpoint | Params | Description |
|----------|--------|-------------|
| `GET /` | — | Main web UI |
| `GET /debug` | — | Debug console (auto-refresh every 1 s) |
| `GET /api/status` | — | Full JSON state (settings + profiles) |
| `GET /api/set` | see below | Update one or more settings |
| `GET /api/preview` | — | Replay the transition animation |
| `GET /api/debug` | — | Live diagnostics JSON |
| `GET /api/profile/save` | `name` | Save current settings as named profile |
| `GET /api/profile/load` | `name` | Load named profile into active settings |
| `GET /api/profile/delete` | `name` | Delete named profile |

### `/api/set` parameters

| Parameter | Range | Description |
|-----------|-------|-------------|
| `dashMode` | `0–2` | 0 = OFF · 1 = ON · 2 = AUTO |
| `underOn` | `0–1` | Underglow on/off |
| `ambientBri` | `0–255` | Ambient brightness |
| `interiorBri` | `0–255` | Interior-light brightness (AUTO mode) |
| `colorR/G/B` | `0–255` | RGB color components |
| `cctMode` | `0–1` | 1 = CCT white · 0 = RGB |
| `cctK` | `1800–7600` | Color temperature in Kelvin |
| `effect` | `0–4` | Transition effect ID |
| `duration` | `100–5000` | Transition duration in ms |
| `contEffect` | `0–3` | Continuous effect ID |
| `contSpeed` | `1–10` | Speed for breathing / rainbow / color cycle |
| `rainbowRange` | `5–100` | Hue range for rainbow effect (% of spectrum) |

---

## Debug Console

Open `http://carlights.local/debug` (or `/192.168.4.1/debug`) to see live system state:

- **System** — uptime, CPU frequency, free heap, connected WiFi clients
- **Lock** — `locked_car` flag, FSM state, ms since last pulse
- **GPIO Pins** — raw ADC values on 32/33, digital state on 34/35, relay output
- **LED Strips** — on/off, active brightness, running animations with progress bar
- **Settings** — active dash mode, underglow, interior sensor, NVS dirty flag

Refreshes every 1 second automatically.

---

## Project Structure

```
CarLights/
├── CarLights.ino   Main sketch — setup, loop, web handlers, lock FSM
├── config.h        Pins, LED counts, enums, structs, DEFAULT_SETTINGS
├── effects.h       Transition & continuous effects, CCT→RGB conversion
├── webui.h         Web UI + debug page as PROGMEM strings (HTML/CSS/JS)
├── platformio.ini  Board: esp32dev · lib: Adafruit NeoPixel ^1.12.0
└── src/
    └── main.cpp    PlatformIO entry shim (#includes CarLights.ino)
```

---

## Dependencies

Managed automatically by PlatformIO:

| Library | Version |
|---------|---------|
| [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) | ^1.12.0 |

Built-in ESP32 Arduino libraries: `WiFi` · `WebServer` · `ESPmDNS` · `Preferences`.

---

## Planned Features

### Exterior Underglow
Full underbody perimeter strip for exterior ambient lighting.
- Independent color, brightness, and effect from the interior strips.
- Respects the lock FSM — off when armed, restores on unlock.
- Planned effects: static color, breathing, color cycle, music/RPM reactive.

### Rear Passenger Footwell Lighting
WS2812B strip under the front seats facing rearward.
- Separate brightness and color settings from the dashboard strip.
- AUTO mode synced with the interior light sensor.
- Requires new `LightSettings` fields: `rearFootOn`, `rearFootBrightness`.

### Dome / Ceiling Lighting
Strip along the headliner or A/B/C pillars for overhead ambient fill.
- Lower default brightness than the dashboard strip.
- Can follow the interior light sensor signal (AUTO mode).
- Requires a new data pin and `NUM_LEDS_DOME` in `config.h`.

### Per-Zone Effect Independence
Each zone (dashboard, underglow, footwell, dome) with its own transition and continuous effect settings.
- `LightSettings` struct will need per-zone sub-structs.
- **NVS blob format will change** — existing saved settings will be discarded on first boot after the update.

---

## License

MIT License — free to use, modify, and share.
