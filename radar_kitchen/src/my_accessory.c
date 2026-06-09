/*
 * my_accessory.c
 * HomeKit accessory definition for Kitchen Radar + CO2 relay
 */

#include <homekit/homekit.h>
#include <homekit/characteristics.h>

void my_accessory_identify(homekit_value_t _value) {
    printf("Radar Kitchen: identify\n");
}

// ----- Occupancy (local radar) -----
homekit_characteristic_t cha_occupancy = HOMEKIT_CHARACTERISTIC_(OCCUPANCY_DETECTED, 0);

// ----- CO2 relay (received via ESP-NOW from CO2 monitor) -----
homekit_characteristic_t cha_temperature = HOMEKIT_CHARACTERISTIC_(CURRENT_TEMPERATURE, 20.0);
homekit_characteristic_t cha_humidity    = HOMEKIT_CHARACTERISTIC_(CURRENT_RELATIVE_HUMIDITY, 50.0);
homekit_characteristic_t cha_air_quality = HOMEKIT_CHARACTERISTIC_(AIR_QUALITY, 1);
homekit_characteristic_t cha_co2_level   = HOMEKIT_CHARACTERISTIC_(CARBON_DIOXIDE_LEVEL, 400.0);

// ----- CO2 Light switch (on/off only — brightness via physical button) -----
homekit_characteristic_t cha_light_on = HOMEKIT_CHARACTERISTIC_(ON, false);

homekit_accessory_t *accessories[] = {
    HOMEKIT_ACCESSORY(.id=1, .category=homekit_accessory_category_sensor, .services=(homekit_service_t*[]) {
        HOMEKIT_SERVICE(ACCESSORY_INFORMATION, .characteristics=(homekit_characteristic_t*[]) {
            HOMEKIT_CHARACTERISTIC(NAME, "Kitchen Radar"),
            HOMEKIT_CHARACTERISTIC(MANUFACTURER, "DIY"),
            HOMEKIT_CHARACTERISTIC(SERIAL_NUMBER, "LD2410-001"),
            HOMEKIT_CHARACTERISTIC(MODEL, "D1Mini-LD2410"),
            HOMEKIT_CHARACTERISTIC(FIRMWARE_REVISION, "2.0"),
            HOMEKIT_CHARACTERISTIC(IDENTIFY, my_accessory_identify),
            NULL
        }),
        HOMEKIT_SERVICE(OCCUPANCY_SENSOR, .primary=true, .characteristics=(homekit_characteristic_t*[]) {
            &cha_occupancy,
            HOMEKIT_CHARACTERISTIC(NAME, "Kitchen Presence"),
            NULL
        }),
        HOMEKIT_SERVICE(TEMPERATURE_SENSOR, .characteristics=(homekit_characteristic_t*[]) {
            &cha_temperature,
            HOMEKIT_CHARACTERISTIC(NAME, "CO2 Monitor Temp"),
            NULL
        }),
        HOMEKIT_SERVICE(HUMIDITY_SENSOR, .characteristics=(homekit_characteristic_t*[]) {
            &cha_humidity,
            HOMEKIT_CHARACTERISTIC(NAME, "CO2 Monitor Humidity"),
            NULL
        }),
        HOMEKIT_SERVICE(AIR_QUALITY_SENSOR, .characteristics=(homekit_characteristic_t*[]) {
            &cha_air_quality,
            &cha_co2_level,
            HOMEKIT_CHARACTERISTIC(NAME, "CO2 Monitor Air"),
            NULL
        }),
        HOMEKIT_SERVICE(SWITCH, .characteristics=(homekit_characteristic_t*[]) {
            &cha_light_on,
            HOMEKIT_CHARACTERISTIC(NAME, "CO2 Light"),
            NULL
        }),
        NULL
    }),
    NULL
};

homekit_server_config_t config = {
    .accessories = accessories,
    .password = "382-95-164"
};
