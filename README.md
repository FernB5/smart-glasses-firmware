# Smart Glasses Firmware

ESP32-S3 firmware for AI Smart Glasses, my Senior Design project at UTRGV (May 2026). The glasses are meant to help visually impaired users: a camera in the frame feeds an Android app that uses Gemini to describe what's in front of the user, and a distance sensor drives a vibration motor when something gets too close.

This repo is the code that runs on the glasses. The Android app is here: [Fizzzn/SmartGlassesai](https://github.com/Fizzzn/SmartGlassesai).

## What it does

- Connects to a home or phone hotspot network, or starts its own access point if that fails
- Serves a live MJPEG preview (320x240) and full-resolution still captures (800x600) over HTTP
- Reads a VL53L1X time-of-flight sensor about 16 times per second
- Buzzes a haptic motor when an object is closer than 0.8 m, buzzing faster the closer it gets (every 600 ms near 0.8 m, down to every 80 ms up close)
- Uses Wi-Fi power saving and reduced transmit power to keep heat down inside the frame

## Hardware

| Part | Notes |
|---|---|
| Seeed Studio XIAO ESP32S3 Sense | OV2640 camera, 8 MB PSRAM |
| VL53L1X time-of-flight sensor | I2C, address 0x29 |
| DRV2605L haptic driver + vibration motor | I2C, same bus as the ToF sensor |
| 3.7 V 1000 mAh LiPo | Charged by a TP4056, boosted to 5 V by an MT3608 |

### Wiring

| Signal | XIAO pin |
|---|---|
| I2C SDA (ToF + DRV2605) | D4 |
| I2C SCL (ToF + DRV2605) | D5 |
| ToF power | 3V3 |

The camera uses the Sense board's built-in connector, so its pins are fixed (see `config.h`).

## HTTP endpoints

| Endpoint | Returns |
|---|---|
| `/stream` | Live MJPEG preview |
| `/capture` | One full-resolution JPEG |
| `/tof` | `{"distance_mm": 523, "obstacle": true}` |
| `/net` | Current Wi-Fi mode and IP |
| `/` | List of endpoints |

## Building

1. Install the **esp32** board package in Arduino IDE and select **XIAO_ESP32S3**.
2. Under Tools, set **PSRAM** to **OPI PSRAM**. The camera won't start without it.
3. Install the **Adafruit VL53L1X** and **Adafruit DRV2605** libraries.
4. Copy `SmartGlassesCam/credentials.example.h` to `SmartGlassesCam/credentials.h` and add your Wi-Fi details.
5. Open `SmartGlassesCam/SmartGlassesCam.ino` and upload.

The serial monitor (115200 baud) prints the IP address to use in the app.

## Files

- `SmartGlassesCam.ino`: Wi-Fi setup, HTTP handlers, main loop
- `camera.cpp`: camera init and switching between stream and capture modes
- `sensors.cpp`: ToF reading and haptic feedback
- `config.h`: pins, timing, and thresholds

## Credits

Built with Humberto Rodriguez, who worked on the firmware and hardware with me. The app repo above is on his account ([Fizzzn](https://github.com/Fizzzn)), but the app was also a joint effort.
