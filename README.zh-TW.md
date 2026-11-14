[English](README.md) · **繁體中文**

# Kitchen HomeKit Devices
<img width="1024" height="768" alt="IMG_3577" src="removed-image" />
<img width="1024" height="768" alt="IMG_3576" src="removed-image" />

兩套 ESP8266 韌體，把廚房裡的 LD2410B 人體存在雷達和繼電器控制的燈接進 Apple HomeKit。

## 一眼看懂

| | |
|---|---|
| 問題 | 人體存在雷達、繼電器燈和 CO2 檯燈都要能在 Apple HomeKit 裡用，但檯燈本身沒有 Wi-Fi/HomeKit。 |
| 做了什麼 | `radar_kitchen` 回報人體存在並透過 ESP-NOW 幫 CO2 檯燈做橋接；`light_relay` 是 HomeKit 繼電器開關。 |
| 結果 | 兩套韌體都正常運作中，燈光連動靠 Apple Home 自動化。 |
| 技術 | ESP8266 (D1 Mini、ESP-01S) · PlatformIO · [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266) · ESP-NOW |
| 狀態 | 已封存（專案已完成，留作個人參考） |

## 運作方式

```
          ┌──────────────────────────┐         ESP-NOW (ch 6)
          │  radar_kitchen (D1 Mini) │◄───────────────────────────┐
          │  LD2410B mmWave radar    │                            │
          │  HomeKit OccupancySensor │      ┌─────────────────────┴─────────┐
          │  + ESP-NOW hub           │      │  CO2 desk lamp (ESP32)         │
          │   • relays CO2 sensors   │      │  SCD41 + BME280 + NeoPixel     │
          │   • forwards light cmds  │─────►│  (separate repo: CO2)          │
          └────────────┬─────────────┘      └────────────────────────────────┘
                       │ HomeKit (Wi-Fi / mDNS)
                       ▼
                 Apple Home  ──automation──►  light_relay (ESP-01S) → relay → light
```

- **`radar_kitchen/`**：D1 Mini 上接 **LD2410B 毫米波（mmWave）人體存在雷達**，在 HomeKit 裡顯示成一個 **OccupancySensor**，同時當 CO2 檯燈監測器的 **ESP-NOW 集線器（hub）**。
- 這台 hub 把檯燈的溫度/濕度/CO2 轉進 HomeKit，也把 HomeKit 的燈光開/關命令轉回檯燈。
- 跟 `radar_kitchen` 用 ESP-NOW 配對的**二氧化碳檯燈監測器**放在另一個 repo（ESP32 專案）。`radar_kitchen` 就是它的 HomeKit 橋接器：檯燈本身沒有 Wi-Fi/HomeKit。
- **`light_relay/`**：ESP-01S **繼電器**，在 HomeKit 裡顯示成一個 **Switch**，用來控燈。同一份程式碼編出兩種版本：`kitchen` 和 `workdesk`。
- `light_relay` 是**獨立**的，跟雷達之間沒有 ESP-NOW 也沒有 MQTT 連線。
- 人在就開燈這件事交給 **HomeKit 自動化**（Apple Home）處理，裝置之間不直接互相控制：雷達回報人體存在，繼電器提供開關，Home 把兩者串起來。

## 建置 / 執行

WiFi 憑證不進 git。兩套韌體都讀 `src/secrets.h`（已列在 gitignore）。建置前先把各自的範本複製一份：

```bash
cp radar_kitchen/src/secrets.example.h radar_kitchen/src/secrets.h
cp light_relay/src/secrets.example.h  light_relay/src/secrets.h
```

雷達（D1 Mini），走 USB 或 OTA：

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # OTA → upload_port in platformio.ini
```

繼電器（ESP-01S），每種燈一個版本：

```bash
cd light_relay
pio run -e kitchen  -t upload
pio run -e workdesk -t upload
```

HomeKit 設定代碼留在 `my_accessory.c` 裡。這些代碼要區網存取加上未配對的裝置才有用，所以自己的裝置請換掉。配對碼列在 [docs/radar_kitchen.zh-TW.md](docs/radar_kitchen.zh-TW.md) 和 [docs/light_relay.zh-TW.md](docs/light_relay.zh-TW.md)。

## 目錄結構

```
README.md / README.zh-TW.md   本檔與英文版
docs/                         各韌體細節（英文 + 繁中）
radar_kitchen/                人體存在雷達 + ESP-NOW 集線器（D1 Mini）
light_relay/                  HomeKit 繼電器開關（ESP-01S）
```

## 限制與待辦

- **繼電器極性**：兩個版本目前在 `main.cpp` 裡都寫成高電位觸發（`RELAY_ON = HIGH`）。`platformio.ini` 裡說 workdesk 是「active-LOW」的註解已經過時。如果你的繼電器模組是低電位觸發，請把該版本的 `RELAY_ON`/`RELAY_OFF` 對調。
- CO2 檯燈的韌體不在這個 repo。
- 各韌體的細節（腳位、service、時序、建置 flag）看 [docs/radar_kitchen.zh-TW.md](docs/radar_kitchen.zh-TW.md) 和 [docs/light_relay.zh-TW.md](docs/light_relay.zh-TW.md)。

## 授權條款

未指定授權條款 —— 個人/參考專案。
