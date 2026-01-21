/*
 * Garage Door Controller - Main Application
 *
 * ESP32-C6 Zigbee garage door controller for Home Assistant.
 *
 * Features:
 * - Zigbee Home Automation compatible
 * - Door open/close control via push button relay
 * - Door position sensing via limit switches
 * - Safety beam obstruction detection
 * - Force operation mode (10 second hold)
 *
 * Hardware:
 * - Adafruit ESP32-C6 Feather
 * - Adafruit Latching Mini Relay FeatherWing
 * - Adafruit Terminal Block Breakout FeatherWing
 *
 * Connects to: Genie Aladdin 1020L garage door opener
 */

#include "esp_log.h"
#include "garage_door_zb.h"

static const char *TAG = "GARAGE_DOOR_MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "Garage Door Controller Starting");
    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "Hardware: ESP32-C6 Feather");
    ESP_LOGI(TAG, "Firmware Version: 1.0.0");

    /* Initialize Zigbee garage door controller */
    garage_door_zb_init();

    ESP_LOGI(TAG, "Initialization complete");
    ESP_LOGI(TAG, "Waiting for Zigbee network...");
}
