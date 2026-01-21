/*
 * Zigbee Garage Door Controller
 *
 * Implements a Zigbee Home Automation device for garage door control.
 * Compatible with Home Assistant ZHA integration.
 */

#pragma once

#include "esp_zigbee_core.h"
#include "gpio_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Zigbee Configuration */
#define INSTALLCODE_POLICY_ENABLE       false
#define ED_AGING_TIMEOUT                ESP_ZB_ED_AGING_TIMEOUT_64MIN
#define ED_KEEP_ALIVE                   3000    /* milliseconds */
#define ESP_ZB_PRIMARY_CHANNEL_MASK     ESP_ZB_TRANSCEIVER_ALL_CHANNELS_MASK

/* Endpoint IDs */
#define EP_PUSH_BUTTON          10  /* Push button control (momentary relay pulse) */
#define EP_FORCE_BUTTON         11  /* Force button control (10 second hold) */
#define EP_DOOR_OPEN_SENSOR     12  /* Binary sensor: door is open */
#define EP_DOOR_CLOSED_SENSOR   13  /* Binary sensor: door is closed */
#define EP_SAFETY_BEAM_SENSOR   14  /* Binary sensor: safety beam obstructed */

/* Manufacturer Information */
#define MANUFACTURER_NAME   "\x0C""GarageDoorCtl"   /* Length-prefixed string */
#define MODEL_IDENTIFIER    "\x10""ESP32C6-GDC-v1.0"

/* Custom Cluster IDs (in manufacturer-specific range 0xFC00-0xFFFF) */
#define CLUSTER_ID_GARAGE_DOOR_STATUS   0xFC00

/* Custom Attribute IDs for Garage Door Status Cluster */
#define ATTR_DOOR_STATE         0x0000  /* enum8: door_state_t */
#define ATTR_SAFETY_BEAM        0x0001  /* bool: true if obstructed */
#define ATTR_OPEN_LIMIT         0x0002  /* bool: true if at open limit */
#define ATTR_CLOSE_LIMIT        0x0003  /* bool: true if at close limit */

/* Zigbee End Device Configuration */
#define ESP_ZB_ZED_CONFIG()                                         \
    {                                                               \
        .esp_zb_role = ESP_ZB_DEVICE_TYPE_ED,                       \
        .install_code_policy = INSTALLCODE_POLICY_ENABLE,           \
        .nwk_cfg.zed_cfg = {                                        \
            .ed_timeout = ED_AGING_TIMEOUT,                         \
            .keep_alive = ED_KEEP_ALIVE,                            \
        },                                                          \
    }

#define ESP_ZB_DEFAULT_RADIO_CONFIG()                               \
    {                                                               \
        .radio_mode = ZB_RADIO_MODE_NATIVE,                         \
    }

#define ESP_ZB_DEFAULT_HOST_CONFIG()                                \
    {                                                               \
        .host_connection_mode = ZB_HOST_CONNECTION_MODE_NONE,       \
    }

/**
 * @brief Initialize the Zigbee garage door controller
 *
 * Sets up the Zigbee stack, creates endpoints and clusters,
 * and starts network operations.
 */
void garage_door_zb_init(void);

/**
 * @brief Update Zigbee attributes with current sensor states
 *
 * Called when sensor states change to update the Zigbee attributes
 * and send reports to the coordinator.
 */
void garage_door_zb_update_sensors(void);

/**
 * @brief Report door state change to Zigbee network
 *
 * @param state Current door state
 */
void garage_door_zb_report_state(door_state_t state);

#ifdef __cplusplus
}
#endif
