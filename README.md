# esp32c5

![GitHub License](https://img.shields.io/github/license/kreier/esp32c5)
![GitHub Release](https://img.shields.io/github/v/release/kreier/esp32c5)
[![Build & Deploy Pages](https://github.com/kreier/esp32c5/actions/workflows/pages-and-firmware.yml/badge.svg)](https://github.com/kreier/esp32c5/actions/workflows/pages-and-firmware.yml)

Projects, firmware, and tools for the **ESP32-C5** (RISC-V single-core 240 MHz dual-band **2.4 GHz & 5 GHz Wi-Fi 6 / 802.11ax**, **Bluetooth LE 5.x**, and **IEEE 802.15.4** for **Zigbee** and **Thread / Matter**).

🌐 **Rich Web Studio, SQLite History & USB Flasher:** [https://kreier.github.io/esp32c5/](https://kreier.github.io/esp32c5/)

---

## Hardware Targets

| Feature | Waveshare ESP32-C5-WIFI6-KIT N32R8-M | DIYmall ESP32-C5 Mini v1.0 |
| :--- | :--- | :--- |
| **MCU** | ESP32-C5-WROOM-1 (32-bit RISC-V @ 240 MHz) | ESP32-C5 (32-bit RISC-V @ 240 MHz) |
| **Memory** | 384 KB SRAM, 8 MB PSRAM, 32 MB Flash | 384 KB SRAM, 4 MB Flash |
| **Radios** | Dual-band **2.4 GHz & 5 GHz Wi-Fi 6**, BLE 5.x, IEEE 802.15.4 (Zigbee 3.0 / Thread / Matter) | Dual-band **2.4 GHz & 5 GHz Wi-Fi 6**, BLE 5.x, IEEE 802.15.4 |
| **Onboard LED** | **GPIO27** (WS2812B-0807 RGB LED) + Power/Charge Red LEDs | **GPIO23** (Blue LED, active-LOW: `LOW`=ON, `HIGH`=OFF; no RGB LED) + Red 3.3V LED |
| **BOOT / Switch** | **GPIO28** (Active LOW, internal pull-up) | Verify with `firmware/Pinout-Finder/` |
| **Other** | BAT_ADC (200K/100K) on **GPIO6**, USB-C, LiPo charger | Antenna Switch suspected on **GPIO26** |
| **Partition Scheme** | `min_spiffs` — Minimal SPIFFS (**1.9 MB × 2 OTA** app slots, 128 KB SPIFFS) | `min_spiffs` — Minimal SPIFFS (**1.9 MB × 2 OTA** app slots) |

<img src="docs/esp32c5_Mini_front.jpg" width="49%"> <img src="docs/esp32c5_Mini_back.jpg" width="49%">

See [docs/README.md](docs/README.md) for Waveshare KIT pinout images and [schematic](docs/ESP32-C5-WIFI6-KIT-NXRX-Schematic.pdf).

---

## Projects

### 1. SpectraC5 (`firmware/C5-Ether/`)

**SpectraC5** is a standalone dual-band (**2.4 GHz + 5 GHz**) multi-protocol spectrum & device monitor running directly on an ESP32-C5.

- **Dual-Band Wi-Fi 6 / 5 / 4 / Legacy Scanner (2.4 GHz CH 1–13 & 5 GHz CH 36–165):** Uses `WIFI_BAND_MODE_AUTO` to measure per-channel congestion, RSSI, SSID, BSSID, band (`2.4G` / `5G`), and PHY generation (`802.11ax` / `ac` / `n` / `g` / `b`).
- **BLE 5.x / 4.x Scanner:** Identifies vendors, continuity/beacon payloads, and decodes environmental sensor advertisements (**Xiaomi MiBeacon `0xFE95`**, **Qingping `0xFDCD`**, **PVVX/ATC `0x181A`** temperature, humidity, and battery).
- **IEEE 802.15.4 Scanner (CH 11–26):** Time-multiplexed promiscuous radio capture classifying **Zigbee** and **Thread / Matter** frames, PAN ID, LQI, and RSSI.
- **RGB LED Status Indicator (GPIO27):** Cyan (Wi-Fi scan), Blue (BLE scan), Magenta (802.15.4 scan), Green (Connected/Idle), Amber pulsing (Captive Portal), Warm White (OTA), Red (Error).
- **BOOT Button Config Mode (GPIO28):** Hold **BOOT** for **3 seconds** anytime to enter **Captive Portal Wi-Fi Setup Mode** (`C5-Spectrum-Setup` at `192.168.4.1`).
- **Dual Web Interface:**
  1. **Embedded Dashboard** at `http://c5-scanner.local/` (works standalone directly from the ESP32-C5).
  2. **SpectraC5 Studio (GitHub Pages)** at [kreier.github.io/esp32c5](https://kreier.github.io/esp32c5/) with **SQLite (`sql.js` + IndexedDB)** history, **2.4 GHz + 5 GHz + 802.15.4** charts, **USB Web Flasher** (`esp-web-tools`), and **Web Serial** live bridge.

### 2. DIYmall Pinout Finder (`firmware/Pinout-Finder/`)

Interactive USB Serial (`115200` baud) utility to determine the exact GPIO pinout of the **DIYmall ESP32-C5 Mini v1.0** (or any unknown ESP32-C5 board):
- Safely excludes USB (`GPIO13`/`14`) and Flash/PSRAM (`GPIO15`–`22`) pins.
- **Switch/Button Watcher (`s` / `d`):** Monitors all safe GPIOs in real time and prints the exact GPIO when you press the onboard switch.
- **LED Scanner (`a` / `l` / `t <pin>`):** Cycles through safe GPIOs testing active-HIGH, active-LOW, and WS2812 RGB pulses to pinpoint the blue LED.
- **Antenna Switch Probe (`w <pin>`):** Compares Wi-Fi RSSI with a candidate pin driven `LOW` vs `HIGH` (e.g., `w 26`).

### 3. Multi-Band Performance Benchmark (`firmware/Band-Benchmark/`)

Measures and compares RF & network performance across all ESP32-C5 bands over USB Serial (`115200` baud):
- **Wi-Fi 2.4 GHz** (`WIFI_BAND_MODE_2G_ONLY`) & **Wi-Fi 5 GHz** (`WIFI_BAND_MODE_5G_ONLY`): scan time, AP count, best/average RSSI, association time, TCP connect RTT, and throughput.
- **BLE 5.x / 4.x**: device discovery rate, PHY breakdown, and RSSI.
- **Zigbee & Thread / Matter (IEEE 802.15.4 CH 11–26)**: 16-channel sweep time, frame rate, RSSI, and LQI.
- Outputs a Markdown/ASCII comparison table and `#BENCH:{...}` JSON summary.

### 4. Blink (`firmware/Blink/`)

Minimal WS2812 RGB LED test sketch (`GPIO27` for Waveshare KIT / Zero, `GPIO8` for LCD-1.47).

---

## Repository Structure

```text
esp32c5/
├── .github/workflows/       # CI: compile firmware, publish GitHub Releases & Pages
├── docs/
│   ├── README.md            # Hardware, pinouts, schematics & images
│   ├── ESP32-C5-WIFI6-KIT-NXRX-Schematic.pdf
│   └── ESP32-C5-Zero.pdf
├── firmware/
│   ├── C5-Ether/            # SpectraC5 dual-band station firmware
│   ├── Pinout-Finder/       # DIYmall ESP32-C5 Mini pinout discovery tool
│   ├── Band-Benchmark/      # 2.4G / 5G / BLE / Zigbee / Thread-Matter benchmark
│   └── Blink/               # Minimal WS2812 RGB LED test
├── web/                     # GitHub Pages rich UI (SpectraC5 Studio + SQLite + Flasher)
├── CHANGELOG.md             # Version history (Keep a Changelog)
├── CONTRIBUTING.md          # Contribution & new-project guidelines
├── LICENSE                  # MIT License
└── README.md                # This file
```

---

## Quick Start

### Option A: Flash via Browser (USB Web Flasher)
1. Open [https://kreier.github.io/esp32c5/](https://kreier.github.io/esp32c5/) in Chrome or Edge.
2. Connect your ESP32-C5 via USB-C.
3. Click **Install SpectraC5 over USB** under the **USB Flasher & OTA** tab.

### Option B: Build & Flash with `arduino-cli`
Requires `esp32:esp32` Arduino Core with ESP32-C5 support:

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32c5:CDCOnBoot=cdc,PartitionScheme=min_spiffs,FlashSize=4M" \
  --output-dir build \
  firmware/C5-Ether

arduino-cli upload \
  -p /dev/ttyACM0 \
  --fqbn "esp32:esp32:esp32c5:CDCOnBoot=cdc,PartitionScheme=min_spiffs,FlashSize=4M" \
  firmware/C5-Ether
```

## License

[MIT License](LICENSE) &copy; 2026 Matthias Kreier
