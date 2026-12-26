# RickWiFi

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

#define SSID "Free Wifi"  // Fill as your trick WiFi name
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