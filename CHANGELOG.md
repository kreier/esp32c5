# Changelog

All notable changes to this repository and the **SpectraC5** firmware/web studio are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.2.0] - 2026-12-11

### Added
- **Repository Restructure (`esp32c6`-aligned):**
  - Reorganized sketches under `firmware/` (`C5-Ether`, `Pinout-Finder`, `Band-Benchmark`, `Blink`), added `web/` for GitHub Pages, `CONTRIBUTING.md`, `docs/README.md`, and `.github/workflows/pages-and-firmware.yml`.
- **SpectraC5 (`firmware/C5-Ether/`):**
  - Dual-band **2.4 GHz (CH 1–13) & 5 GHz (CH 36–165)** Wi-Fi 6 / Wi-Fi 5 (802.11ac) / Wi-Fi 4 / Legacy scanner.
  - **BLE 5.x / 4.x** scanner with Xiaomi MiBeacon (`0xFE95`), Qingping (`0xFDCD`), and PVVX/ATC (`0x181A`) environmental sensor decoding.
  - **IEEE 802.15.4** promiscuous scanner (CH 11–26) for Zigbee & Thread / Matter.
  - Autonomous RAM history buffers (10-minute channel buckets, 10-minute sensor averages, daily battery averages, Wi-Fi & 802.15.4 registries), SNTP UTC sync, passive-by-default scanning, Captive Portal setup (`C5-Spectrum-Setup`), mDNS (`http://c5-scanner.local/`), and GitHub Releases HTTPS OTA (`min_spiffs`).
- **SpectraC5 Studio (`web/`):**
  - GitHub Pages dashboard with 2.4 GHz + 5 GHz Wi-Fi congestion charts, IEEE 802.15.4 chart, band filter, SQLite (`sql.js` + IndexedDB) persistence, USB Web Serial bridge, and `esp-web-tools` USB Web Flasher for ESP32-C5.
- **DIYmall ESP32-C5 Mini Pinout Finder (`firmware/Pinout-Finder/`):**
  - Interactive & automatic GPIO discovery tool over USB Serial (`115200` baud) that safely skips USB (`GPIO13`/`14`) and Flash/PSRAM (`GPIO15`–`22`) pins to identify onboard LEDs (standard & WS2812), switches/buttons, and RF antenna switch pins.
- **Multi-Band Performance Benchmark (`firmware/Band-Benchmark/`):**
  - Measures scan latency, RSSI, connection time, TCP/UDP throughput, and RTT across **2.4 GHz Wi-Fi**, **5 GHz Wi-Fi**, **BLE 5.x**, **Zigbee (802.15.4)**, and **Thread / Matter (802.15.4)** with a comparative summary table and `#BENCH:` JSON output.

## [0.1.0] - 2026-12-03

### Added
- Initial ESP32-C5 repository setup with Waveshare KIT & DIYmall Mini documentation and `blink.ino` RGB LED example.
