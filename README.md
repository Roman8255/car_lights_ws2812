# 🚗 CarLights — ESP32 WS2812 Car LED Controller

> WiFi-controlled WS2812B LED lighting system for car interior & underglow, built on ESP32.  
> Control everything from a mobile-friendly web UI — no app required.

---

## ✨ Features

| Feature | Details |
|---|---|
| **Dashboard strip** | OFF / ON / AUTO mode (auto-dims when interior light is on) |
| **Underglow strip** | Independent on/off control |
| **Color modes** | Full RGB picker **or** warm-to-cool white (CCT 1800 K – 7600 K) |
| **Brightness** | Separate ambient & interior-light brightness |
| **Transition effects** | Instant, Linear fade, From center, From edges, Wave |
| **Continuous effects** | Static • Breathing • Rainbow |
| **Profiles** | Save / load / delete up to 8 named light presets |
| **Physical button** | Short press → cycle Dash mode · Long press → cycle profiles |
| **Door lock detection** | ISR-based pulse detection on lock-diode input |
| **Persistent settings** | Stored in NVS flash (survives reboots) |
| **mDNS** | Access via `http://carlights.local` |

---

## 🔧 Hardware

| Component | Details |
|---|---|
| MCU | ESP32 DevKit v4 |
| LED strips | WS2812B (NeoPixel-compatible) |
| Dashboard strip | GPIO **5**, 20 LEDs |
| Underglow strip | GPIO **4**, 40 LEDs |
| Interior light sensor | GPIO **32** (analog) |
| Rear light sensor | GPIO **33** (analog, reserved) |
| Console button | GPIO **34** |
| LED converter relay | GPIO **22** |
| Door lock diode input | GPIO **23** (interrupt) |

### Wiring overview

```
ESP32
 ├─ GPIO 5  ──► Dashboard WS2812B DIN
 ├─ GPIO 4  ──► Underglow WS2812B DIN
 ├─ GPIO 32 ◄── Interior light sensor (analog)
 ├─ GPIO 34 ◄── Console button
 ├─ GPIO 22 ──► Relay (LED converter enable)
 └─ GPIO 23 ◄── Lock diode (interrupt)
```

> **Power:** Supply the LED strips directly from the 12 V → 5 V converter.  
> Control the converter via the relay on GPIO 22.

---

## 📡 WiFi / Web UI

After flashing, the ESP32 creates an Access Point:

| | |
|---|---|
| **SSID** | `CarLights` |
| **Password** | `carlights123` |
| **IP** | `http://192.168.4.1` |
| **mDNS** | `http://carlights.local` |

The web UI is a single-page dark-themed app served directly from flash (no external assets needed).  
It works on any modern mobile or desktop browser.

---

## 🛠 Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- ESP32 Arduino core (installed automatically by PlatformIO)

### Clone & build

```bash
git clone https://github.com/romanbednarik/car_lights_ws2812.git
cd car_lights_ws2812
pio run
```

### Upload to ESP32

```bash
pio run --target upload
```

Or use the PlatformIO sidebar in VS Code: **Upload** (Ctrl+Alt+U).

### Monitor serial output

```bash
pio device monitor
```

Baud rate: `115200`

---

## 📁 Project Structure

```
CarLights/
├── CarLights.ino        # Main sketch — setup, loop, web handlers, LED logic
├── config.h             # Pins, LED counts, enums, structs
├── effects.h            # Transition & continuous LED effects, CCT→RGB conversion
├── webui.h              # Embedded single-page web UI (HTML/CSS/JS in PROGMEM)
├── platformio.ini       # PlatformIO project config
└── src/
    └── main.cpp         # PlatformIO entry point (calls Arduino setup/loop)
```

---

## 🎨 Effects Reference

### Transition effects (on strip power-on)

| ID | Name | Description |
|---|---|---|
| 0 | Instant | No animation, immediate |
| 1 | Linear | Smooth linear fade in |
| 2 | From center | Lights spread outward from strip center |
| 3 | From edges | Lights close inward from both ends |
| 4 | Wave | Color sweeps left to right |

### Continuous effects (while strip is on)

| ID | Name | Description |
|---|---|---|
| 0 | None | Static solid color |
| 1 | Breathing | Slow sine-wave brightness pulsing |
| 2 | Rainbow | Cycling hue across entire strip |

---

## 🌡️ CCT Mode

When CCT mode is enabled, the color is computed from a Kelvin value instead of RGB:

- **1800 K** — warm candlelight orange
- **3000 K** — warm white
- **4000 K** — neutral white
- **6500 K** — daylight
- **7600 K** — cool blue-white

---

## 📱 REST API

All endpoints accept HTTP GET with query parameters.

| Endpoint | Parameters | Description |
|---|---|---|
| `GET /` | — | Serve web UI |
| `GET /api/status` | — | Full JSON state (settings + profiles) |
| `GET /api/set` | see below | Update settings |
| `GET /api/preview` | — | Replay transition animation |
| `GET /api/profile/save` | `name` | Save current settings as named profile |
| `GET /api/profile/load` | `name` | Load named profile |
| `GET /api/profile/delete` | `name` | Delete named profile |

### `/api/set` parameters

| Param | Range | Description |
|---|---|---|
| `dashMode` | 0–2 | 0=OFF, 1=ON, 2=AUTO |
| `underOn` | 0–1 | Underglow on/off |
| `ambientBri` | 0–255 | Ambient brightness |
| `interiorBri` | 0–255 | Interior-light brightness |
| `colorR/G/B` | 0–255 | RGB color |
| `cctMode` | 0–1 | 1=CCT white, 0=RGB |
| `cctK` | 1800–7600 | Color temperature in Kelvin |
| `effect` | 0–4 | Transition effect ID |
| `duration` | 100–5000 | Transition duration in ms |
| `contEffect` | 0–2 | Continuous effect ID |

---

## 📦 Dependencies

Managed automatically by PlatformIO:

| Library | Version |
|---|---|
| [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) | ^1.12.0 |

Built-in ESP32 Arduino libraries used: `WiFi`, `WebServer`, `ESPmDNS`, `Preferences`.

---

## 📄 License

MIT License — feel free to use, modify, and share.
