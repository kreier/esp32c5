# ESP32-C5 Hardware Documentation

This folder contains hardware documentation, board photos, and schematics for the ESP32-C5 boards in this repository.

## Waveshare ESP32-C5-WIFI6-KIT N32R8-M

- **BOOT Button:** `GPIO28`
- **RGB LED (WS2812B-0807):** `GPIO27`
- **BAT_ADC:** `GPIO6` (200K/100K voltage divider)
- **Red Power LED:** 3.3 V rail
- **Red Charge LED:** Battery present (3K resistor)

Reference links:
- [Waveshare Wiki](https://docs.waveshare.com/ESP32-C5-WIFI6-KIT)
- [Waveshare Resources](https://docs.waveshare.com/ESP32-C5-WIFI6-KIT/Resources-And-Documents)
- [Schematic PDF](ESP32-C5-WIFI6-KIT-NXRX-Schematic.pdf)
- [ESP32-C5-Zero PDF](ESP32-C5-Zero.pdf)

![Details](ESP32-C5-WIFI6-KIT-N16R8-details-13.jpg)

![Details pins](ESP32-C5-WIFI6-KIT-N16R8-details-inter.jpg)

![Details schematic](ESP32-C5-WIFI6-KIT-N16R8-details-11.jpg)

## DIYmall ESP32-C5 Mini v1.0

- **Blue LED:** **GPIO23** (active-LOW: `LOW` = ON, `HIGH` = OFF; no RGB LED)
- **Red Power LED:** 3.3 V rail
- **Antenna Switch:** suspected `GPIO24`–`GPIO28` (use `r` in `Pinout-Finder` to sweep)
- **BOOT / Switch:** verify with `s` in `Pinout-Finder`

![Front](esp32c5_Mini_front.jpg)

![Back](esp32c5_Mini_back.jpg)
