**English** · [繁體中文](README.zh-TW.md)

# Kitchen HomeKit Devices
<img width="1024" height="768" alt="IMG_3577" src="removed-image" />
<img width="1024" height="768" alt="IMG_3576" src="removed-image" />

Two ESP8266 firmwares that bring an LD2410B presence radar and a relay-driven
lamp into Apple HomeKit for a home kitchen setup.

## At a glance

| | |
|---|---|
| Problem | A presence radar, a relay light and a CO2 desk lamp need to work in Apple HomeKit. The lamp has no Wi-Fi/HomeKit of its own. |
| What I built | `radar_kitchen` publishes occupancy and bridges the CO2 lamp over ESP-NOW. `light_relay` is a HomeKit relay switch. |
| Result | Both firmwares are working. Presence-driven lighting runs through Apple Home automations. |
| Stack | ESP8266 (D1 Mini, ESP-01S) · PlatformIO · [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266) · ESP-NOW |
| Status | Archived (finished, personal reference project) |

## How it works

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

- **`radar_kitchen/`**: an **LD2410B mmWave presence radar** on a D1 Mini. It
  exposes a HomeKit **OccupancySensor** and acts as the **ESP-NOW hub** for the
  CO2 desk-lamp monitor.
- The hub relays the lamp's temp/humidity/CO2 into HomeKit. It forwards HomeKit
  light on/off commands back to the lamp.
- The **CO2 desk-lamp monitor** that pairs with `radar_kitchen` over ESP-NOW
  lives in its own repository (it's an ESP32 project). `radar_kitchen` is the
  HomeKit bridge for it: the lamp has no Wi-Fi/HomeKit of its own.
- **`light_relay/`**: an **ESP-01S relay** that exposes a HomeKit **Switch** to
  drive a light. One codebase, two build variants: `kitchen` and `workdesk`.
- `light_relay` is **independent**: it has no ESP-NOW or MQTT link to the radar.
- Presence-driven lighting is done with **HomeKit automations** (Apple Home),
  not direct device-to-device control. The radar publishes occupancy, the relay
  exposes a switch, and Home ties them together.

## Build / run

WiFi credentials are kept out of git. Each firmware reads `src/secrets.h`
(gitignored). Before building, copy the template in each subfolder:

```bash
cp radar_kitchen/src/secrets.example.h radar_kitchen/src/secrets.h
cp light_relay/src/secrets.example.h  light_relay/src/secrets.h
```

Radar (D1 Mini), over USB or OTA:

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # OTA → upload_port in platformio.ini
```

Relay (ESP-01S), one variant per light:

```bash
cd light_relay
pio run -e kitchen  -t upload
pio run -e workdesk -t upload
```

HomeKit setup codes are left in `my_accessory.c` (they require local-network
access and an unpaired device to be useful). Change them for your own units.
Pairing codes are listed in [docs/radar_kitchen.md](docs/radar_kitchen.md) and
[docs/light_relay.md](docs/light_relay.md).

## Repo layout

```
README.md / README.zh-TW.md   This file and the Chinese version
docs/                         Per-firmware details (EN + zh-TW)
radar_kitchen/                Presence radar + ESP-NOW hub (D1 Mini)
light_relay/                  HomeKit relay switch (ESP-01S)
```

## Limits and open items

- **Relay polarity:** both variants are currently defined active-HIGH in
  `main.cpp` (`RELAY_ON = HIGH`). The `platformio.ini` comment calling workdesk
  "active-LOW" is stale. Flip `RELAY_ON`/`RELAY_OFF` for that variant if your
  relay module is active-LOW.
- The CO2 desk lamp firmware is not in this repository.
- Details on each firmware (pins, services, timing, build flags) are in
  [docs/radar_kitchen.md](docs/radar_kitchen.md) and
  [docs/light_relay.md](docs/light_relay.md).

## License

No license specified — personal/reference projects.
