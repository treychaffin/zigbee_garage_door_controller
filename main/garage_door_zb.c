/*
 * Zigbee Garage Door Controller Implementation
 *
 * Endpoints:
 *   10 - On/Off Switch (relay control)
 *   11 - Binary Input (door open sensor)
 *   12 - Binary Input (door closed sensor)
 *   13 - Binary Input (safety beam sensor)
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "ha/esp_zigbee_ha_standard.h"
#include "garage_door_zb.h"
#include "gpio_driver.h"

static const char *TAG = "GARAGE_DOOR_ZB";

/* Endpoint IDs */
#define EP_RELAY            10
#define EP_DOOR_OPEN        11
#define EP_DOOR_CLOSED      12
#define EP_SAFETY_BEAM      13

/* Track network connection state */
static bool s_connected = false;

/* Forward declarations */
static void bdb_start_top_level_commissioning_cb(uint8_t mode_mask);
static esp_err_t zb_action_handler(esp_zb_core_action_callback_id_t callback_id, const void *message);
static void sensor_change_callback(void);

void esp_zb_app_signal_handler(esp_zb_app_signal_t *signal_struct)
{
    uint32_t *p_sg_p = signal_struct->p_app_signal;
    esp_err_t err_status = signal_struct->esp_err_status;
    esp_zb_app_signal_type_t sig_type = *p_sg_p;

    switch (sig_type) {
    case ESP_ZB_ZDO_SIGNAL_SKIP_STARTUP:
        ESP_LOGI(TAG, "Initialize Zigbee stack");
        esp_zb_bdb_start_top_level_commissioning(ESP_ZB_BDB_MODE_INITIALIZATION);
        break;

    case ESP_ZB_BDB_SIGNAL_DEVICE_FIRST_START:
    case ESP_ZB_BDB_SIGNAL_DEVICE_REBOOT:
        if (err_status == ESP_OK) {
            ESP_LOGI(TAG, "Start network steering");
            esp_zb_bdb_start_top_level_commissioning(ESP_ZB_BDB_MODE_NETWORK_STEERING);
        } else {
            ESP_LOGW(TAG, "Failed to initialize Zigbee stack (status: %s)", esp_err_to_name(err_status));
        }
        break;

    case ESP_ZB_BDB_SIGNAL_STEERING:
        if (err_status == ESP_OK) {
            s_connected = true;
            esp_zb_ieee_addr_t extended_pan_id;
            esp_zb_get_extended_pan_id(extended_pan_id);
            ESP_LOGI(TAG, "Joined network successfully!");
            ESP_LOGI(TAG, "PAN ID: 0x%04hx, Channel: %d", esp_zb_get_pan_id(), esp_zb_get_current_channel());

            /* Configure attribute reporting for binary inputs */
            esp_zb_zcl_reporting_info_t reporting_info = {
                .direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_SRV,
                .ep = EP_DOOR_OPEN,
                .cluster_id = ESP_ZB_ZCL_CLUSTER_ID_BINARY_INPUT,
                .cluster_role = ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
                .attr_id = ESP_ZB_ZCL_ATTR_BINARY_INPUT_PRESENT_VALUE_ID,
                .u.send_info.min_interval = 0,
                .u.send_info.max_interval = 30,
                .u.send_info.delta.u8 = 1,
                .u.send_info.def_min_interval = 0,
                .u.send_info.def_max_interval = 30,
                .dst.profile_id = ESP_ZB_AF_HA_PROFILE_ID,
                .manuf_code = ESP_ZB_ZCL_ATTR_NON_MANUFACTURER_SPECIFIC,
            };
            esp_zb_zcl_update_reporting_info(&reporting_info);

            reporting_info.ep = EP_DOOR_CLOSED;
            esp_zb_zcl_update_reporting_info(&reporting_info);

            reporting_info.ep = EP_SAFETY_BEAM;
            esp_zb_zcl_update_reporting_info(&reporting_info);

            ESP_LOGI(TAG, "Configured attribute reporting for binary inputs");

            /* Update sensor states now that we're connected */
            sensor_change_callback();
        } else {
            s_connected = false;
            ESP_LOGI(TAG, "Network steering failed (status: %s)", esp_err_to_name(err_status));
            esp_zb_scheduler_alarm((esp_zb_callback_t)bdb_start_top_level_commissioning_cb,
                                   ESP_ZB_BDB_MODE_NETWORK_STEERING, 1000);
        }
        break;

    default:
        ESP_LOGI(TAG, "ZDO signal: %s (0x%x), status: %s",
                 esp_zb_zdo_signal_to_string(sig_type), sig_type, esp_err_to_name(err_status));
        break;
    }
}

static void bdb_start_top_level_commissioning_cb(uint8_t mode_mask)
{
    ESP_RETURN_ON_FALSE(esp_zb_bdb_start_top_level_commissioning(mode_mask) == ESP_OK,
                        , TAG, "Failed to start Zigbee commissioning");
}

static esp_err_t zb_attribute_handler(const esp_zb_zcl_set_attr_value_message_t *message)
{
    ESP_RETURN_ON_FALSE(message, ESP_FAIL, TAG, "Empty message");

    ESP_LOGI(TAG, "Attribute set: endpoint(%d), cluster(0x%04x), attribute(0x%04x)",
             message->info.dst_endpoint, message->info.cluster, message->attribute.id);

    /* Handle On/Off commands for relay control - check cluster only since we have one On/Off endpoint */
    if (message->info.cluster == ESP_ZB_ZCL_CLUSTER_ID_ON_OFF &&
        message->attribute.id == ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID) {

        bool value = message->attribute.data.value ? *(bool *)message->attribute.data.value : false;
        ESP_LOGI(TAG, ">>> RELAY COMMAND: %s <<<", value ? "SET (close)" : "RESET (open)");

        if (value) {
            gpio_driver_set_relay();
        } else {
            gpio_driver_reset_relay();
        }
    }

    return ESP_OK;
}

static esp_err_t zb_action_handler(esp_zb_core_action_callback_id_t callback_id, const void *message)
{
    esp_err_t ret = ESP_OK;

    switch (callback_id) {
    case ESP_ZB_CORE_SET_ATTR_VALUE_CB_ID:
        ret = zb_attribute_handler((esp_zb_zcl_set_attr_value_message_t *)message);
        break;
    default:
        ESP_LOGD(TAG, "Receive Zigbee action(0x%x) callback", callback_id);
        break;
    }

    return ret;
}

/* Update a binary input present value attribute */
static void update_binary_input(uint8_t endpoint, bool value)
{
    if (!s_connected) {
        return;
    }

    /* Update the attribute value with notify to trigger report */
    esp_zb_zcl_status_t status = esp_zb_zcl_set_attribute_val(
        endpoint,
        ESP_ZB_ZCL_CLUSTER_ID_BINARY_INPUT,
        ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
        ESP_ZB_ZCL_ATTR_BINARY_INPUT_PRESENT_VALUE_ID,
        &value,
        true);

    if (status != ESP_ZB_ZCL_STATUS_SUCCESS) {
        ESP_LOGW(TAG, "Failed to set attr EP%d: %d", endpoint, status);
    } else {
        ESP_LOGI(TAG, "Updated EP%d value: %d", endpoint, value);
    }
}

/* Callback when sensor GPIO states change */
static void sensor_change_callback(void)
{
    bool door_open = gpio_driver_is_door_open();
    bool door_closed = gpio_driver_is_door_closed();
    bool beam_obstructed = gpio_driver_is_beam_obstructed();

    ESP_LOGI(TAG, "Sensor update - Open: %d, Closed: %d, Beam: %d",
             door_open, door_closed, beam_obstructed);

    update_binary_input(EP_DOOR_OPEN, door_open);
    update_binary_input(EP_DOOR_CLOSED, door_closed);
    update_binary_input(EP_SAFETY_BEAM, beam_obstructed);
}

/* Create a binary input cluster */
static esp_zb_cluster_list_t *create_binary_input_cluster_list(bool initial_value)
{
    esp_zb_cluster_list_t *cluster_list = esp_zb_zcl_cluster_list_create();

    /* Basic cluster (required) */
    esp_zb_basic_cluster_cfg_t basic_cfg = {
        .zcl_version = ESP_ZB_ZCL_BASIC_ZCL_VERSION_DEFAULT_VALUE,
        .power_source = 0x01,  /* Mains single phase */
    };
    esp_zb_attribute_list_t *basic_cluster = esp_zb_basic_cluster_create(&basic_cfg);
    esp_zb_cluster_list_add_basic_cluster(cluster_list, basic_cluster, ESP_ZB_ZCL_CLUSTER_SERVER_ROLE);

    /* Identify cluster (required) */
    esp_zb_identify_cluster_cfg_t identify_cfg = {
        .identify_time = 0,
    };
    esp_zb_attribute_list_t *identify_cluster = esp_zb_identify_cluster_create(&identify_cfg);
    esp_zb_cluster_list_add_identify_cluster(cluster_list, identify_cluster, ESP_ZB_ZCL_CLUSTER_SERVER_ROLE);

    /* Binary Input cluster - create manually to set present_value as reportable */
    esp_zb_attribute_list_t *binary_cluster = esp_zb_zcl_attr_list_create(ESP_ZB_ZCL_CLUSTER_ID_BINARY_INPUT);

    /* Add required attributes */
    bool out_of_service = false;
    esp_zb_binary_input_cluster_add_attr(binary_cluster, ESP_ZB_ZCL_ATTR_BINARY_INPUT_OUT_OF_SERVICE_ID, &out_of_service);

    uint8_t status_flags = 0;
    esp_zb_binary_input_cluster_add_attr(binary_cluster, ESP_ZB_ZCL_ATTR_BINARY_INPUT_STATUS_FLAGS_ID, &status_flags);

    /* Add present_value with REPORTABLE access */
    bool present_val = initial_value;
    esp_zb_cluster_add_attr(binary_cluster,
                            ESP_ZB_ZCL_CLUSTER_ID_BINARY_INPUT,
                            ESP_ZB_ZCL_ATTR_BINARY_INPUT_PRESENT_VALUE_ID,
                            ESP_ZB_ZCL_ATTR_TYPE_BOOL,
                            ESP_ZB_ZCL_ATTR_ACCESS_READ_WRITE | ESP_ZB_ZCL_ATTR_ACCESS_REPORTING,
                            &present_val);

    esp_zb_cluster_list_add_binary_input_cluster(cluster_list, binary_cluster, ESP_ZB_ZCL_CLUSTER_SERVER_ROLE);

    return cluster_list;
}

static void esp_zb_task(void *pvParameters)
{
    /* Initialize Zigbee stack as End Device */
    esp_zb_cfg_t zb_nwk_cfg = ESP_ZB_ZED_CONFIG();
    esp_zb_init(&zb_nwk_cfg);

    /* Create endpoint list */
    esp_zb_ep_list_t *ep_list = esp_zb_ep_list_create();

    /* Endpoint 10: On/Off Output (relay control) */
    esp_zb_on_off_light_cfg_t light_cfg = ESP_ZB_DEFAULT_ON_OFF_LIGHT_CONFIG();
    esp_zb_endpoint_config_t relay_ep_cfg = {
        .endpoint = EP_RELAY,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_ON_OFF_OUTPUT_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, esp_zb_on_off_light_clusters_create(&light_cfg), relay_ep_cfg);

    /* Endpoint 11: Door Open sensor */
    bool door_open_init = gpio_driver_is_door_open();
    esp_zb_endpoint_config_t door_open_ep_cfg = {
        .endpoint = EP_DOOR_OPEN,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_SIMPLE_SENSOR_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, create_binary_input_cluster_list(door_open_init), door_open_ep_cfg);

    /* Endpoint 12: Door Closed sensor */
    bool door_closed_init = gpio_driver_is_door_closed();
    esp_zb_endpoint_config_t door_closed_ep_cfg = {
        .endpoint = EP_DOOR_CLOSED,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_SIMPLE_SENSOR_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, create_binary_input_cluster_list(door_closed_init), door_closed_ep_cfg);

    /* Endpoint 13: Safety Beam sensor */
    bool beam_init = gpio_driver_is_beam_obstructed();
    esp_zb_endpoint_config_t beam_ep_cfg = {
        .endpoint = EP_SAFETY_BEAM,
        .app_profile_id = ESP_ZB_AF_HA_PROFILE_ID,
        .app_device_id = ESP_ZB_HA_SIMPLE_SENSOR_DEVICE_ID,
        .app_device_version = 0,
    };
    esp_zb_ep_list_add_ep(ep_list, create_binary_input_cluster_list(beam_init), beam_ep_cfg);

    esp_zb_device_register(ep_list);
    esp_zb_core_action_handler_register(zb_action_handler);
    esp_zb_set_primary_network_channel_set(ESP_ZB_TRANSCEIVER_ALL_CHANNELS_MASK);

    ESP_ERROR_CHECK(esp_zb_start(false));
    ESP_LOGI(TAG, "Zigbee stack started");
    esp_zb_stack_main_loop();
}

void garage_door_zb_init(void)
{
    ESP_ERROR_CHECK(gpio_driver_init());

    /* Register sensor change callback */
    gpio_driver_register_callback(sensor_change_callback);

    esp_zb_platform_config_t config = {
        .radio_config = ESP_ZB_DEFAULT_RADIO_CONFIG(),
        .host_config = ESP_ZB_DEFAULT_HOST_CONFIG(),
    };

    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_zb_platform_config(&config));

    xTaskCreate(esp_zb_task, "Zigbee_main", 4096, NULL, 5, NULL);
}

void garage_door_zb_update_sensors(void)
{
    sensor_change_callback();
}

void garage_door_zb_report_state(door_state_t state)
{
    /* State derived from binary sensors */
}
