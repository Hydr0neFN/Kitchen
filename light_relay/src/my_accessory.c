#include <homekit/homekit.h>
#include <homekit/characteristics.h>

void my_accessory_identify(homekit_value_t _value) {
  printf("accessory identify\n");
}

homekit_characteristic_t cha_switch_on = HOMEKIT_CHARACTERISTIC_(ON, false);

#if defined(DEVICE_KITCHEN)
  homekit_characteristic_t cha_name = HOMEKIT_CHARACTERISTIC_(NAME, "Kitchen Light");
#elif defined(DEVICE_WORKDESK)
  homekit_characteristic_t cha_name = HOMEKIT_CHARACTERISTIC_(NAME, "Workdesk Light");
#endif

homekit_accessory_t *accessories[] = {
  HOMEKIT_ACCESSORY(.id=1, .category=homekit_accessory_category_switch, .services=(homekit_service_t*[]) {
    HOMEKIT_SERVICE(ACCESSORY_INFORMATION, .characteristics=(homekit_characteristic_t*[]) {
#if defined(DEVICE_KITCHEN)
      HOMEKIT_CHARACTERISTIC(NAME, "Kitchen Light"),
      HOMEKIT_CHARACTERISTIC(SERIAL_NUMBER, "KL001"),
#elif defined(DEVICE_WORKDESK)
      HOMEKIT_CHARACTERISTIC(NAME, "Workdesk Light"),
      HOMEKIT_CHARACTERISTIC(SERIAL_NUMBER, "WD001"),
#endif
      HOMEKIT_CHARACTERISTIC(MANUFACTURER, "DIY"),
      HOMEKIT_CHARACTERISTIC(MODEL, "ESP-01S Relay"),
      HOMEKIT_CHARACTERISTIC(FIRMWARE_REVISION, "1.0"),
      HOMEKIT_CHARACTERISTIC(IDENTIFY, my_accessory_identify),
      NULL
    }),
    HOMEKIT_SERVICE(SWITCH, .primary=true, .characteristics=(homekit_characteristic_t*[]) {
      &cha_name,
      &cha_switch_on,
      NULL
    }),
    NULL
  }),
  NULL
};

homekit_server_config_t config = {
  .accessories = accessories,
#if defined(DEVICE_KITCHEN)
  .password = "681-18-397",
  .setupId = "KL01"
#elif defined(DEVICE_WORKDESK)
  .password = "527-31-846",
  .setupId = "WD01"
#endif
};
