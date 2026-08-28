[English](README.md) · **繁體中文**

# Kitchen HomeKit Devices
<img width="1024" height="768" alt="IMG_3577" src="removed-image" />
<img width="1024" height="768" alt="IMG_3576" src="removed-image" />

用於 Apple HomeKit 廚房配置的兩套 ESP8266 韌體：

- **`radar_kitchen/`** —— 安裝於 D1 Mini 上的 **LD2410B 毫米波（mmWave）人體存在雷達**，對外公開 HomeKit **OccupancySensor**，並作為獨立二氧化碳檯燈監測器的 **ESP-NOW 集線器（hub）**（將其溫度/濕度/CO2 數據轉發至 HomeKit，並將 HomeKit 的燈光開/關命令轉發回檯燈）。
- **`light_relay/`** —— 一個公開 HomeKit **Switch** 以驅動燈光的 **ESP-01S 繼電器**。單一程式碼庫，兩種建置版本：`kitchen` 與 `workdesk`。

> 兩者皆正常運作中。基於人體存在的燈光控制是透過 **HomeKit 自動化**（Apple Home）實現，而非裝置間的直接控制：雷達發布人體存在狀態，繼電器提供開關介面，並由 Home 將兩者連結在一起。

## 系統架構圖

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

透過 ESP-NOW 與 `radar_kitchen` 配對的**二氧化碳檯燈監測器**位於其獨立的儲存庫中（為 ESP32 專案）。`radar_kitchen` 是它的 HomeKit 橋接器：該檯燈本身沒有 Wi-Fi/HomeKit 功能。

> 注意：`light_relay` 是**獨立運作**的 —— 它與雷達之間沒有 ESP-NOW 或 MQTT 連線。它只是一個普通的 HomeKit 開關；雷達→燈光的連動行為是由 Apple Home 自動化完成。

---

## radar_kitchen — 人體存在雷達 + ESP-NOW 集線器

**開發板：** D1 Mini (ESP8266) · **函式庫：** [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266)

### 硬體 / 腳位

| Signal | GPIO | D-pin |
|--------|------|-------|
| LD2410B RX (SoftwareSerial) | 4 | D2 |
| LD2410B TX (SoftwareSerial) | 5 | D1 |

LD2410B 運作於 115200 baud（韌體在開機時透過雷達的設定指令強制切換，先以 256000 發送，再以 115200 發送）。

### HomeKit 配件（感測器類別）

| Service | Source |
|---------|--------|
| OccupancySensor "Kitchen Presence" | 本地 LD2410B 雷達 |
| TemperatureSensor / HumiditySensor | CO2 檯燈，透過 ESP-NOW |
| AirQualitySensor + CO2 level | CO2 檯燈，透過 ESP-NOW |
| Switch "CO2 Light" | 轉發開/關至 CO2 檯燈 |

設定代碼：`382-95-164`（於 `src/my_accessory.c` 中修改）。

### ESP-NOW 連結（通道 6）

- **接收** 來自檯燈的 `CO2Packet` `{ int16 co2, float temp, float hum, uint8 lightOn }`；對端 MAC 位址於執行階段動態學習。
- **發送** `TimePacket`（提供檯燈時鐘使用的 Unix 時間，頻率限制 ≤ 每 60 秒一次）以及當 HomeKit 切換開關時發送 `LightCommand`（開/關）。

### 重要邏輯說明

- 雷達訊號具備 700 ms 的人體存在防彈跳（debounce）處理。
- HomeKit 推送頻率限制：人體存在狀態每 3 秒 / 狀態變更時推送；感測器數據 ≤ 每 30 秒推送一次（每 3 秒推送 4 次通知會使 HomeKit TLS 工作階段過載）。
- ESP-NOW 接收回呼函式僅執行 memcpy 與設定旗標；所有 WiFi/ESP-NOW/HomeKit 呼叫皆延後至 `loop()` 執行（在 ISR 中斷環境中呼叫它們會導致 ESP8266 當機）。
- 在 WiFi 重新連線時裝置會**重新開機** —— 呼叫兩次 `arduino_homekit_setup()` 會導致堆積記憶體（heap）流失並引發當機。
- NTP 時區寫死為 `CET-1CEST`（此時鐘資訊會傳送給 CO2 檯燈）。

### 建置

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # OTA → upload_port in platformio.ini
```

---

## light_relay — HomeKit 繼電器開關

**開發板：** ESP-01S (ESP8266, 1 MB) · **函式庫：** [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266)

極簡的 HomeKit Switch：`ON` 特性（characteristic）驅動位於 **GPIO0 (D3)** 上的繼電器。包含 5 秒的 WiFi 看門狗（watchdog），在斷線後重新連線並重新廣播 HomeKit 服務。

### 兩種建置版本

| Env | Device name | HomeKit setup code | setupId |
|-----|-------------|--------------------|---------|
| `kitchen` | Kitchen Light | `681-18-397` | KL01 |
| `workdesk` | Workdesk Light | `527-31-846` | WD01 |

在編譯時期透過 `-DDEVICE_KITCHEN` / `-DDEVICE_WORKDESK` 進行選擇。

```bash
cd light_relay
pio run -e kitchen  -t upload
pio run -e workdesk -t upload
```

> 繼電器極性：兩個版本目前在 `main.cpp` 中皆定義為高電位觸發（active-HIGH，`RELAY_ON = HIGH`）。`platformio.ini` 中稱 workdesk 為「低電位觸發（active-LOW）」的註解已過時 —— 如果你的繼電器模組為低電位觸發，請針對該版本反轉 `RELAY_ON`/`RELAY_OFF`。

---

## 憑證資訊

WiFi 憑證資訊不會納入 git 版本控制。每套韌體都會讀取 `src/secrets.h`（已加入 gitignore）。在建置前，請複製各子資料夾中的範本：

```bash
cp radar_kitchen/src/secrets.example.h radar_kitchen/src/secrets.h
cp light_relay/src/secrets.example.h  light_relay/src/secrets.h
```

HomeKit 設定代碼保留在 `my_accessory.c` 中（需要區域網路存取權限且為未配對裝置才有作用）—— 請為你自己的裝置進行修改。

## 授權條款

未指定授權條款 —— 個人/參考專案。
