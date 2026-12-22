[English](radar_kitchen.md) · **繁體中文**

# radar_kitchen — 人體存在雷達 + ESP-NOW 集線器

**開發板：** D1 Mini (ESP8266) · **函式庫：** [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266)

## 硬體 / 腳位

| Signal | GPIO | D-pin |
|--------|------|-------|
| ESP 接收，接雷達的 TX (SoftwareSerial) | 4 | D2 |
| ESP 傳送，接雷達的 RX (SoftwareSerial) | 5 | D1 |

韌體用 115200 baud 和 LD2410B 溝通。開機時會先對雷達送「改成 115200」的指令，以 256000 和 115200 各送一次。

## HomeKit 配件（感測器類別）

| Service | Source |
|---------|--------|
| OccupancySensor "Kitchen Presence" | 本地 LD2410B 雷達 |
| TemperatureSensor / HumiditySensor | CO2 檯燈，走 ESP-NOW |
| AirQualitySensor + CO2 level | CO2 檯燈，走 ESP-NOW |
| Switch "CO2 Light" | 把開/關轉發給 CO2 檯燈 |

設定代碼：`382-95-164`（在 `src/my_accessory.c` 裡改）。

## ESP-NOW 連線（通道 6）

- **收**：檯燈送來的 `CO2Packet` `{ int16 co2, float temp, float hum, uint8 lightOn }`，對端 MAC 在執行時才學到。
- **送**：`TimePacket`（給檯燈時鐘用的 Unix 時間，最多每 60 秒送一次），以及 HomeKit 切換開關時送出的 `LightCommand`（開/關）。

## 幾個要注意的邏輯

- 雷達訊號有 700 ms 的人體存在防彈跳（debounce）。
- HomeKit 推送有節流：人體存在狀態每 3 秒或狀態一變就推；感測器數據最多每 30 秒推一次（本來每 3 秒推 4 次通知，把 HomeKit 的 TLS session 操到撐不住）。
- ESP-NOW 接收 callback 只做 memcpy 和設旗標；所有 WiFi/ESP-NOW/HomeKit 呼叫都延後到 `loop()` 執行（在 ISR context 裡呼叫會讓 ESP8266 當掉）。
- WiFi 重連時裝置會**重開機**，因為 `arduino_homekit_setup()` 呼叫兩次會漏 heap 然後 crash。
- NTP 時區寫死成 `CET-1CEST`（這個時間會再轉給 CO2 檯燈）。

## 建置

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # OTA → upload_port in platformio.ini
```
