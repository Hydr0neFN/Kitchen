#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <SoftwareSerial.h>
#include <espnow.h>
#include <arduino_homekit_server.h>
#include <time.h>
#include "secrets.h"   // WiFi credentials — gitignored, see secrets.example.h

// ----- USER SETTINGS -----
const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

#define ESPNOW_CHANNEL 6

// ----- LD2410B UART -----
#define LD2410_RX_PIN  4      // D2
#define LD2410_TX_PIN  5      // D1
#define LD2410_BAUD    115200

static SoftwareSerial radarSerial(LD2410_RX_PIN, LD2410_TX_PIN);

// LD2410B command bytes
static const uint8_t CMD_ENTER_CFG[] = {0xFD,0xFC,0xFB,0xFA, 0x04,0x00, 0xFF,0x00,0x00,0x00, 0x04,0x03,0x02,0x01};
static const uint8_t CMD_SET_115200[] = {0xFD,0xFC,0xFB,0xFA, 0x04,0x00, 0xA1,0x00,0x05,0x00, 0x04,0x03,0x02,0x01};
static const uint8_t CMD_LEAVE_CFG[] = {0xFD,0xFC,0xFB,0xFA, 0x02,0x00, 0xFE,0x00, 0x04,0x03,0x02,0x01};

static void sendSwitchCmd(uint32_t baud) {
    radarSerial.begin(baud);
    delay(100);
    radarSerial.write(CMD_ENTER_CFG,  sizeof(CMD_ENTER_CFG));  delay(50);
    radarSerial.write(CMD_SET_115200, sizeof(CMD_SET_115200)); delay(50);
    radarSerial.write(CMD_LEAVE_CFG,  sizeof(CMD_LEAVE_CFG));  delay(100);
    radarSerial.end();
}

// LD2410 frame parsing state
static uint8_t  rxBuf[64];
static uint8_t  rxLen    = 0;
static bool     inFrame  = false;

// Parsed radar state
static bool     radarPresent    = false;
static bool     hkPresent       = false;
static uint32_t lastHkPush      = 0;
static uint32_t presentSince    = 0;
#define PRESENT_HOLDOFF_MS  700
static uint8_t  lastTargetState  = 0;
static uint16_t lastMovingDist   = 0;
static uint8_t  lastMovingEnergy = 0;
static uint16_t lastStaticDist   = 0;
static uint8_t  lastStaticEnergy = 0;
static uint16_t lastDetectDist   = 0;


// ----- HOMEKIT -----
extern "C" homekit_server_config_t config;
extern "C" homekit_characteristic_t cha_occupancy;
extern "C" homekit_characteristic_t cha_temperature;
extern "C" homekit_characteristic_t cha_humidity;
extern "C" homekit_characteristic_t cha_air_quality;
extern "C" homekit_characteristic_t cha_co2_level;
extern "C" homekit_characteristic_t cha_light_on;

// ----- WiFi watchdog -----
static uint32_t lastWifiCheck = 0;
static bool     wifiWasLost   = false;

// ----- ESP-NOW: CO2 packet from ESP32 -----
struct __attribute__((packed)) CO2Packet {
  int16_t co2;
  float   temp;
  float   hum;
  uint8_t lightOn;
};

struct __attribute__((packed)) TimePacket {
  uint32_t unixUtc;
};

struct __attribute__((packed)) LightCommand {
  uint8_t on;
};

static bool    lightCmdPending  = false;
static uint8_t lightCmdValue    = 0;
static uint8_t co2Mac[6]        = {};
static bool    co2PeerKnown     = false;  // MAC stored, peer not yet added
static bool    co2PeerAdded     = false;  // esp_now_add_peer() done in loop()
static bool    timeSendPending  = false;  // send time reply in loop(), not in callback
static bool    lightSyncPending = false;  // notify HomeKit in loop(), not in callback
static bool    lightSyncValue   = false;

void light_on_setter(const homekit_value_t value) {
  cha_light_on.value.bool_value = value.bool_value;
  lightCmdValue   = value.bool_value ? 1 : 0;
  lightCmdPending = true;
}

static int16_t rxCO2  = 0;
static float   rxTemp = 0;
static float   rxHum  = 0;
static bool     co2DataNew       = false;
static uint32_t lastCO2Recv      = 0;
static uint32_t lastHkSensorPush = 0;   // throttle sensor notifications to every 30s
static uint32_t lastTimeSent     = 0;   // throttle time reply to every 60s

static uint8_t co2ToAirQuality(int16_t co2) {
  if (co2 < 600)  return 1;  // Excellent
  if (co2 < 1000) return 2;  // Good
  if (co2 < 1500) return 3;  // Fair
  if (co2 < 2000) return 4;  // Inferior
  return 5;                   // Poor
}

// IMPORTANT: only do memcpy + flag sets here — no esp_now or homekit calls.
// On ESP8266 the receive callback runs in SDK interrupt context; calling
// WiFi/ESP-NOW functions from here corrupts state and causes a crash.
void onCO2Recv(uint8_t *mac, uint8_t *data, uint8_t len) {
  if (len != sizeof(CO2Packet)) return;
  CO2Packet pkt;
  memcpy(&pkt, data, sizeof(pkt));
  rxCO2  = pkt.co2;
  rxTemp = pkt.temp;
  rxHum  = pkt.hum;
  co2DataNew  = true;
  lastCO2Recv = millis();

  if (!co2PeerKnown) {
    memcpy(co2Mac, mac, 6);
    co2PeerKnown = true;  // esp_now_add_peer() deferred to loop()
  }

  bool lightOn = pkt.lightOn != 0;
  if (cha_light_on.value.bool_value != lightOn) {
    lightSyncValue   = lightOn;
    lightSyncPending = true;  // homekit_characteristic_notify() deferred to loop()
  }

  timeSendPending = true;  // esp_now_send() deferred to loop()
}

// LD2410 frame tail/header
static const uint8_t FRAME_HEADER[] = {0xF4, 0xF3, 0xF2, 0xF1};
static const uint8_t FRAME_TAIL[]   = {0xF8, 0xF7, 0xF6, 0xF5};

static bool parseFrame(const uint8_t* buf, uint8_t len) {
    if (len < 23)       return false;
    if (buf[6] != 0x02) return false;
    if (buf[7] != 0xAA) return false;
    lastTargetState  = buf[8];
    lastMovingDist   = buf[9]  | (buf[10] << 8);
    lastMovingEnergy = buf[11];
    lastStaticDist   = buf[12] | (buf[13] << 8);
    lastStaticEnergy = buf[14];
    lastDetectDist   = buf[15] | (buf[16] << 8);
    if (lastTargetState != 0x00) {
        if (presentSince == 0) presentSince = millis();
        if (millis() - presentSince >= PRESENT_HOLDOFF_MS) radarPresent = true;
    } else {
        presentSince = 0;
        radarPresent = false;
    }
    return true;
}


static void feedByte(uint8_t b) {
    static uint8_t headerMatch = 0;
    static uint8_t tailMatch   = 0;

    if (!inFrame) {
        if (b == FRAME_HEADER[headerMatch]) {
            rxBuf[headerMatch] = b;
            headerMatch++;
            if (headerMatch == 4) { rxLen = 4; inFrame = true; headerMatch = 0; tailMatch = 0; }
        } else {
            headerMatch = (b == FRAME_HEADER[0]) ? 1 : 0;
        }
    } else {
        if (rxLen < sizeof(rxBuf)) rxBuf[rxLen++] = b;
        if (b == FRAME_TAIL[tailMatch]) {
            tailMatch++;
            if (tailMatch == 4) { parseFrame(rxBuf, rxLen); inFrame = false; rxLen = 0; tailMatch = 0; }
        } else {
            tailMatch = (b == FRAME_TAIL[0]) ? 1 : 0;
        }
    }
}

void setup() {
    Serial.begin(115200);

    sendSwitchCmd(256000);
    sendSwitchCmd(115200);
    radarSerial.begin(LD2410_BAUD);

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
    Serial.printf("WiFi connected: %s\n", WiFi.localIP().toString().c_str());

    // NTP for Dutch time (used to send clock to CO2 monitor)
    configTime(3600, 3600, "nl.pool.ntp.org");
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();

    // ESP-NOW (WiFi must be up first so we're on the router's channel)
    if (esp_now_init() != 0) {
        Serial.println("ESP-NOW init failed");
    } else {
        esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
        esp_now_register_recv_cb(onCO2Recv);
        Serial.println("ESP-NOW ready (COMBO)");
    Serial.printf("Free heap after init: %u bytes\n", ESP.getFreeHeap());
    }

    ArduinoOTA.setHostname("radar-kitchen");
    ArduinoOTA.begin();

    cha_light_on.setter = light_on_setter;
    arduino_homekit_setup(&config);
}

void loop() {
    ArduinoOTA.handle();

    while (radarSerial.available()) feedByte((uint8_t)radarSerial.read());

    uint32_t now = millis();

    // Register CO2 peer once MAC is known (deferred from callback)
    if (co2PeerKnown && !co2PeerAdded) {
        esp_now_add_peer(co2Mac, ESP_NOW_ROLE_COMBO, ESPNOW_CHANNEL, nullptr, 0);
        co2PeerAdded = true;
    }

    // Send time reply to CO2 monitor — at most once per 60s to avoid flooding the radio
    if (timeSendPending && co2PeerAdded && now - lastTimeSent > 60000) {
        timeSendPending = false;
        lastTimeSent    = now;
        time_t t = time(nullptr);
        if (t > 1000000000UL) {
            TimePacket timePkt = { (uint32_t)t };
            esp_now_send(co2Mac, (uint8_t *)&timePkt, sizeof(timePkt));
        }
    } else if (timeSendPending && now - lastTimeSent <= 60000) {
        timeSendPending = false;  // discard — too soon
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (wifiWasLost) {
            // Clean reboot — calling arduino_homekit_setup() twice leaks heap and crashes.
            Serial.println("WiFi restored, rebooting to reinit HomeKit cleanly...");
            delay(200);
            ESP.restart();
        }
        arduino_homekit_loop();

        // Push occupancy on change or every 3s
        if (radarPresent != hkPresent || now - lastHkPush > 3000) {
            hkPresent    = radarPresent;
            lastHkPush   = now;
            cha_occupancy.value.uint8_value = hkPresent ? 1 : 0;
            homekit_characteristic_notify(&cha_occupancy, cha_occupancy.value);
        }

        // Sync light on/off state to HomeKit (deferred from callback)
        if (lightSyncPending) {
            lightSyncPending = false;
            cha_light_on.value.bool_value = lightSyncValue;
            homekit_characteristic_notify(&cha_light_on, cha_light_on.value);
        }

        // Forward HomeKit light on/off command to CO2 monitor via ESP-NOW
        if (lightCmdPending && co2PeerAdded) {
            lightCmdPending = false;
            LightCommand cmd = { lightCmdValue };
            esp_now_send(co2Mac, (uint8_t *)&cmd, sizeof(cmd));
        }

        // Push CO2 sensor data to HomeKit at most every 30s — 4 notifies every 3s
        // was overloading the HomeKit TLS sessions and causing WDT resets
        if (co2DataNew && now - lastHkSensorPush > 30000) {
            co2DataNew       = false;
            lastHkSensorPush = now;
            cha_temperature.value.float_value = rxTemp;
            homekit_characteristic_notify(&cha_temperature, cha_temperature.value);
            cha_humidity.value.float_value = rxHum;
            homekit_characteristic_notify(&cha_humidity, cha_humidity.value);
            cha_co2_level.value.float_value = (float)rxCO2;
            homekit_characteristic_notify(&cha_co2_level, cha_co2_level.value);
            cha_air_quality.value.uint8_value = co2ToAirQuality(rxCO2);
            homekit_characteristic_notify(&cha_air_quality, cha_air_quality.value);
        } else if (co2DataNew) {
            co2DataNew = false;  // discard — too soon, values already updated in structs
        }
    }

    // WiFi watchdog every 5s
    if (now - lastWifiCheck > 5000) {
        lastWifiCheck = now;
        if (WiFi.status() != WL_CONNECTED) {
            if (!wifiWasLost) { wifiWasLost = true; Serial.println("WiFi lost"); }
            WiFi.disconnect();
            WiFi.begin(ssid, password);
        }
    }
}
