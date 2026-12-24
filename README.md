# RCSIM ESP32 Tier 2

> Language: **English** | [Polski](README_PL.md)

**Direct Wi-Fi from MCS Lite or GCS** — select Backpack Wi-Fi and flash the ESP32-S3 CRWF variant. [AP and STA setup](CRSF\ESP32V4_CRSF_MultiLink/README.md#crwf). Ports 12345/12347 below apply to the original UDP transport.

Firmware and migration notes for the RCSIM ESP32 Tier 2 platform. This repository contains legacy Wi-Fi Lite firmware, CRSF over UDP firmware, a USB-to-ESP-NOW dongle, and a MAVLink implementation plan.

## Hardware and firmware

The legacy sketches target ESP32-WROVER / ESP32-CAM boards. CRSF V2 is intended for ESP32-WROVER; the V4 hybrid build targets ESP32-S3. The USB-to-ESP-NOW dongle targets a standard ESP32 board. Check each sketch's pinout and board configuration before compiling or flashing.

In the RCSIM Ground Control Station, select **ESP32 Tier 2 CRSF (UDP)** (`ESP32_CRSF`) for V2/V4. The default control destination is UDP port `12345`; telemetry returns to local port `12347`. The older **ESP32 (WiFi Lite Mode)** (`ESP32`) profile uses CSV control and JSON telemetry. Select the matching profile explicitly after changing firmware.

See the Polish README for the full implementation plan and detailed bench acceptance checklist. V4 remains under development; its operating modes and safety behavior require bench validation. Disconnect the drive before testing. Verify CRSF frame length and CRC, ARM/DISARM thresholds, neutral output, link-loss response, and telemetry before operating a vehicle.

## Build and flash

Open a selected sketch in Arduino IDE or PlatformIO with the board and dependencies stated by that sketch. The ESP32 legacy V2 sketches were compiled with Arduino-ESP32 3.3.12 for WROVER; V4 hybrid was compiled for ESP32-S3 with TinyGPSPlus 1.0.3; the dongle was compiled for a standard ESP32. The archived V3 GPS/FPV sketch does not compile with that current core without selecting an older compatible environment or porting the code.

Set `RCSIM_WIFI_SSID`, `RCSIM_WIFI_PASSWORD`, and, for V4 MicroLink, `RCSIM_TAILSCALE_AUTH_KEY` in a local configuration outside version control. Never commit credentials or firmware images containing personal access keys.

## Dependencies and license

The firmware is licensed under GPL-3.0-only; see [LICENSE](LICENSE). Arduino-ESP32 is LGPL-2.1. Depending on the sketch, external build dependencies include TinyGPSPlus (LGPL-2.1), Adafruit PWM Servo Driver (BSD-3-Clause), Adafruit BusIO (MIT), MPU6050_light (MIT), Adafruit BNO08x (MIT), PPMEncoder (MIT), and Bolderflight SBUS (MIT). These dependencies are not bundled here.

Servo power must come from a separate suitable BEC connected to the PCA9685 V+ terminal, not from the ESP32 5V rail. Follow the project-specific wiring instructions before powering hardware.
