**English** · [繁體中文](README.zh-TW.md)

# Kitchen HomeKit Devices

Two ESP8266 boards that put my kitchen into Apple Home. One has an LD2410B mmWave radar and knows whether somebody is standing there. The other switches the light with a relay. They never talk to each other: an automation in Apple Home connects them.

<p>
<img src="docs/img/radar.jpg" width="400" alt="The LD2410B radar board on a thin white stalk on top of a kitchen cabinet, below the ceiling">
<img src="docs/img/light-driver.jpg" width="400" alt="A 36 W, 24 V LED driver on a tiled wall under a cabinet, with the small switching boards stuck to its side and LED strips above">
</p>

*Left: the radar, on a stalk above the cabinets. Right: the light, with the boards that switch it stuck to the side of the LED driver.*

## Who talks to whom

```mermaid
flowchart TD
    Radar["LD2410B"] -->|UART| Hub["radar_kitchen<br>D1 Mini"]
    Lamp["CO2 desk lamp"] <-->|"ESP-NOW ch 6"| Hub
    Hub -->|HomeKit| Home["Apple Home"]
    Home -->|"automation"| Relay["light_relay<br>ESP-01S"]
    Relay --> Light["Kitchen light"]
```

The radar board has a second job. The [CO2 desk lamp](https://github.com/Hydr0neFN/CO2) has no HomeKit of its own, so it sends its readings here over ESP-NOW, and gets the time and on/off commands back.

| In Apple Home | From |
|---|---|
| Occupancy sensor "Kitchen Presence" | the radar |
| Temperature, humidity, air quality with CO2 level | the lamp |
| Switch "CO2 Light" | the lamp; also follows its physical button |
| Switch "Kitchen Light" or "Workdesk Light" | a relay board, one build for each |

## What kept crashing the radar board

The fixes are still visible in the code:

- **Talking inside the ESP-NOW callback.** Sending or notifying HomeKit from the receive callback crashes an ESP8266. The callback now copies the packet, sets flags and returns; `loop()` does the work.
- **Too many notifications.** Four sensor values every 3 s overloaded the HomeKit TLS sessions and ended in watchdog resets. Sensor values now go out at most every 30 s.
- **Starting HomeKit twice.** Calling the setup again after a Wi-Fi drop leaks heap and crashes. The board now reboots when Wi-Fi comes back.

Presence has its own filter: a target must be there for 700 ms before the sensor says occupied, and it clears as soon as the radar sees nothing.

## Build and flash

Each firmware reads its Wi-Fi name and password from `src/secrets.h`, which is not committed:

```bash
cp radar_kitchen/src/secrets.example.h radar_kitchen/src/secrets.h
cp light_relay/src/secrets.example.h  light_relay/src/secrets.h
```

```bash
cd radar_kitchen
pio run -e d1_mini -t upload          # USB
pio run -e d1_mini_ota -t upload      # over the air; set upload_port in platformio.ini first

cd ../light_relay
pio run -e kitchen  -t upload         # one build for each light
pio run -e workdesk -t upload
```

The HomeKit setup codes are in each `my_accessory.c` and in the docs below. Pick your own before you pair your units.

- [radar_kitchen](docs/radar_kitchen.md): pins, HomeKit services, ESP-NOW packets
- [light_relay](docs/light_relay.md): pins, the two builds, relay polarity

## Loose ends

- Both relay builds are active-high in `main.cpp`. The comment in `platformio.ini` that calls the workdesk one active-low is out of date.
- The relay firmware still calls the HomeKit setup again after a Wi-Fi reconnect, the thing the radar board reboots to avoid.
- ESP-NOW is fixed to channel 6, so the router has to be on channel 6.

The repo is archived. MIT License, see [LICENSE](LICENSE).
