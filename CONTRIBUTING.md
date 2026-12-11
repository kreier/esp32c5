# Contributing to esp32c5

Thank you for contributing to **esp32c5**! This repository collects firmware sketches, documentation, and companion web tools for **ESP32-C5** boards (Waveshare ESP32-C5-WIFI6-KIT, ESP32-C5-Zero, and DIYmall ESP32-C5 Mini v1.0).

## Repository Conventions

### Adding a New Firmware Project
1. Place each standalone Arduino/ESP-IDF project in its own subdirectory under `firmware/<ProjectName>/` (e.g., `firmware/C5-Ether/C5-Ether.ino`).
2. Document the target board FQBN, partition scheme, and pin assignments (e.g., **GPIO27** = WS2812 RGB LED and **GPIO28** = BOOT button on Waveshare KIT/Zero; use `firmware/Pinout-Finder/` to verify pins on other boards).
3. Add a brief project entry to the root [README.md](README.md) and update [CHANGELOG.md](CHANGELOG.md).

### Coding Guidelines (Firmware)
- **Partition Fit:** All OTA-capable sketches must compile cleanly within the `min_spiffs` app slot (**1,966,080 bytes / 1.9 MB**).
- **Dual-Band & Coexistence Safe:** When combining 2.4 GHz / 5 GHz Wi-Fi, BLE, and IEEE 802.15.4, time-slice radio operations cleanly and restore Wi-Fi STA/AP state after 802.15.4 scans. Use `WIFI_BAND_MODE_AUTO` for dual-band scanning, or explicit `WIFI_BAND_MODE_2G_ONLY` / `WIFI_BAND_MODE_5G_ONLY` when isolating bands.
- **No Secrets in Firmware:** Store Wi-Fi credentials exclusively in NVS (`Preferences`) via the Captive Portal or Serial config.
- **Embedded UI Budget:** Keep `PROGMEM` HTML/CSS/JS lean; place heavy visualizations, SQLite analytics, and WebUSB/WebSerial tooling in `web/` (GitHub Pages).

### Architecture Decision Records (ADRs)
Significant architectural changes (partition layouts, dual-band Wi-Fi & radio coexistence strategies, protocol parsers, storage backends) should be documented as a new numbered ADR in `docs/adr/NNNN-short-title.md`.

### Release & CI Workflow
- Pushing to `main` builds the firmware and deploys `web/` + Web Flasher artifacts to GitHub Pages.
- Pushing a version tag (`v*.*.*`) compiles the firmware, updates `CHANGELOG.md`-aligned release notes, and publishes `firmware.bin` and merged flash binaries to **GitHub Releases** for direct ESP32-C5 OTA updates.
