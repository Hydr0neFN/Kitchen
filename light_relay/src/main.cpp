#include <Arduino.h>
#include <arduino_homekit_server.h>
#include <ESP8266WiFi.h>
#include "secrets.h"   // WiFi credentials — gitignored, see secrets.example.h

// ----- USER SETTINGS -----
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// ----- DEVICE CONFIG -----
#if defined(DEVICE_KITCHEN)
  #define RELAY_PIN 0
  #define RELAY_ON  HIGH
  #define RELAY_OFF LOW
  #define DEVICE_NAME "Kitchen Light"
#elif defined(DEVICE_WORKDESK)
  #define RELAY_PIN 0
  #define RELAY_ON  HIGH
  #define RELAY_OFF LOW
  #define DEVICE_NAME "Workdesk Light"
#else
  #error "No device defined. Use -DDEVICE_KITCHEN or -DDEVICE_WORKDESK"
#endif

// ----- HOMEKIT -----
extern "C" homekit_server_config_t config;
extern "C" homekit_characteristic_t cha_switch_on;

void cha_switch_on_setter(const homekit_value_t value) {
  bool on = value.bool_value;
  cha_switch_on.value.bool_value = on;
  digitalWrite(RELAY_PIN, on ? RELAY_ON : RELAY_OFF);
  Serial.printf("Switch: %s\n", on ? "ON" : "OFF");
}

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("=== " DEVICE_NAME " HomeKit Switch ===");

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.printf("Connected! IP: %s RSSI: %d dBm\n",
    WiFi.localIP().toString().c_str(), WiFi.RSSI());

  cha_switch_on.setter = cha_switch_on_setter;
  arduino_homekit_setup(&config);
  Serial.println("HomeKit ready.");
}

static uint32_t lastWifiCheck = 0;
static bool wifiWasLost = false;

void loop() {
  // Only run homekit loop when WiFi is up — avoids stalls during dropout
  if (WiFi.status() == WL_CONNECTED) {
    if (wifiWasLost) {
      wifiWasLost = false;
      Serial.printf("WiFi restored. IP: %s RSSI: %d dBm\n",
        WiFi.localIP().toString().c_str(), WiFi.RSSI());
      // Restart homekit server so it re-advertises cleanly after reconnect
      arduino_homekit_setup(&config);
    }
    arduino_homekit_loop();
  }

  // WiFi watchdog every 5s
  uint32_t now = millis();
  if (now - lastWifiCheck > 5000) {
    lastWifiCheck = now;
    if (WiFi.status() != WL_CONNECTED) {
      if (!wifiWasLost) {
        wifiWasLost = true;
        Serial.println("WiFi lost, waiting for reconnect...");
      }
      WiFi.disconnect();
      WiFi.begin(ssid, password);
    }
  }
}
