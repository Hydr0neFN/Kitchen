[English](light_relay.md) · **繁體中文**

# light_relay — HomeKit 繼電器開關

**開發板：** ESP-01S (ESP8266, 1 MB) · **函式庫：** [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266)

一支最小的 HomeKit Switch：`ON` 特性驅動 **GPIO0 (D3)** 上的繼電器。內建 5 秒一次的 WiFi watchdog，斷線後會重連並重新廣播 HomeKit。

## 兩種建置版本

| Env | Device name | HomeKit setup code | setupId |
|-----|-------------|--------------------|---------|
| `kitchen` | Kitchen Light | `681-18-397` | KL01 |
| `workdesk` | Workdesk Light | `527-31-846` | WD01 |

編譯時用 `-DDEVICE_KITCHEN` / `-DDEVICE_WORKDESK` 選版本。

```bash
cd light_relay
pio run -e kitchen  -t upload
pio run -e workdesk -t upload
```

## 繼電器極性

兩個版本目前在 `main.cpp` 裡都寫成高電位觸發（`RELAY_ON = HIGH`）。`platformio.ini` 裡說 workdesk 是「active-LOW」的註解已經過時。如果你的繼電器模組是低電位觸發，請把該版本的 `RELAY_ON`/`RELAY_OFF` 對調。
