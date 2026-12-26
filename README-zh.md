# RickWiFi

這是一個適用於 ESP32 Dev Kit v1 的趣味惡作劇專案，透過建立假的免費 WiFi 熱點，讓連線的使用者看到 Rick Roll 畫面！

> 中文版由AI翻譯

> [!WARNING]
> 本儲存庫包含僅供測試與教育目的之實驗性程式碼與小技巧。
>
> 本程式碼依「現況」提供，不附帶任何形式的擔保。作者對於因使用本儲存庫而導致的任何錯誤、資料遺失或損害概不負責。**請勿用於正式環境。**

## 開發工具與硬體

- Arduino IDE
- Visual Studio Code
- ESP32 Dev Kit v1

## 設定方式

將 [`config.example.h`](./src/rick-wifi/config.example.h) 複製並重新命名為 `config.h`，接著填入你想要的惡作劇 WiFi 名稱：

```h
#pragma once
#define SSID "Free Wifi" // 填入你的惡作劇 WiFi 名稱
```

## 功能特色

- 免密碼直接連線
- GPIO 2 訊號指示
- 自動踢除已連線裝置
- 自動刷新 MAC 位址
- 自訂 WiFi 名稱
- 顯示 RickRoll 圖片

## 授權條款

請見 [LICENSE](./LICENSE)
