**English** · [繁體中文](light_relay.zh-TW.md)

# light_relay — HomeKit relay switch

**Board:** ESP-01S (ESP8266, 1 MB) · **Lib:**
[Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266)

A minimal HomeKit Switch: the `ON` characteristic drives a relay on **GPIO0
(D3)**. Includes a 5 s WiFi watchdog that reconnects and re-advertises HomeKit
after a dropout.

## Two build variants

| Env | Device name | HomeKit setup code | setupId |
|-----|-------------|--------------------|---------|
| `kitchen` | Kitchen Light | `681-18-397` | KL01 |
| `workdesk` | Workdesk Light | `527-31-846` | WD01 |

Selected at compile time via `-DDEVICE_KITCHEN` / `-DDEVICE_WORKDESK`.

```bash
cd light_relay
pio run -e kitchen  -t upload
pio run -e workdesk -t upload
```

## Relay polarity

Both variants are currently defined active-HIGH in `main.cpp`
(`RELAY_ON = HIGH`). The `platformio.ini` comment calling workdesk "active-LOW"
is stale — flip `RELAY_ON`/`RELAY_OFF` for that variant if your relay module is
active-LOW.
