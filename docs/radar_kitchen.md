**English** · [繁體中文](radar_kitchen.zh-TW.md)

# radar_kitchen — presence radar + ESP-NOW hub

**Board:** D1 Mini (ESP8266) · **Lib:**
[Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266)

## Hardware / pins

| Signal | GPIO | D-pin |
|--------|------|-------|
| ESP receives, from the radar's TX (SoftwareSerial) | 4 | D2 |
| ESP sends, to the radar's RX (SoftwareSerial) | 5 | D1 |

The firmware talks to the LD2410B at 115200 baud. At boot it first sends the
radar a "set 115200" command, once at 256000 baud and once at 115200.

## HomeKit accessory (sensor category)

| Service | Source |
|---------|--------|
| OccupancySensor "Kitchen Presence" | local LD2410B radar |
| TemperatureSensor / HumiditySensor | CO2 lamp, via ESP-NOW |
| AirQualitySensor + CO2 level | CO2 lamp, via ESP-NOW |
| Switch "CO2 Light" | forwards on/off to the CO2 lamp |

Setup code: `382-95-164` (change in `src/my_accessory.c`).

## ESP-NOW link (channel 6)

- **Receives** `CO2Packet` `{ int16 co2, float temp, float hum, uint8 lightOn }`
  from the lamp; peer MAC is learned at runtime.
- **Sends** `TimePacket` (Unix time for the lamp's clock, throttled ≤ once/60 s)
  and `LightCommand` (on/off) when HomeKit toggles the switch.

## Notable logic

- 700 ms presence debounce on the radar signal.
- HomeKit pushes throttled: occupancy every 3 s / on change; sensor data ≤ every
  30 s (4 notifies every 3 s was overloading the HomeKit TLS sessions).
- ESP-NOW receive callback only memcpy's + sets flags; all WiFi/ESP-NOW/HomeKit
  calls are deferred to `loop()` (calling them in the ISR context crashes
  ESP8266).
- On WiFi reconnect the device **reboots** — calling `arduino_homekit_setup()`
  twice leaks heap and crashes.
- NTP timezone hardcoded to `CET-1CEST` (the clock is sent on to the CO2 lamp).

## Build

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # OTA → upload_port in platformio.ini
```
