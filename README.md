# RickWiFi

[![C++](https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](#)
[![ESP32](https://img.shields.io/badge/ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)](#)
[![Arduino](https://img.shields.io/badge/Arduino-008184?style=for-the-badge&logo=arduino&logoColor=white)](#)
[![License](https://img.shields.io/badge/License-MIT-green?style=for-the-badge)](#)

English | [繁體中文](./README-zh.md)

A small trick project for esp32 dev kit v1 create a fake free WiFi and let users watch rick roll!

> [!WARNING]
> This repository contains experimental code and quick tricks intended solely for testing and educational purposes. 
>
> The code is provided "as is", without warranty of any kind. The author assumes no responsibility or liability for any errors, data loss, or damages resulting from the use of this repository. **Do not use in production.**

## Tools

- Arduino IDE
- Visual Studio Code
- Esp32 Dev Kit v1

## Configuration

Edit [`config.example.h`](./src/rick-wifi/config.example.h) as `config.h` and fill your trick WiFi name:

```h
#pragma once

#define SSID "Free Wifi"       // WiFi network name
#define PASS nullptr           // WiFi password (nullptr = open network)
#define KICK_AFTER_MS 7000     // Disconnect timeout in milliseconds
#define MAX_CONNECTION 6       // Maximum number of connected devices
#define LED_PIN 2              // LED GPIO pin
#define TITLE "No free WiFi!"  // WiFi page title
#define DESCRIPTION ""         // WiFi page description (support html)
```

## Features

- No password access
- GPIO 2 signal
- Auto kick connected devices
- Auto refresh MAC
- Customize WiFi name
- RickRoll image display

## License

See [LICENSE](./LICENSE)