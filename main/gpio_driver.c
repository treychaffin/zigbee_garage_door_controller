/*
 * GPIO Driver for Garage Door Controller
 *
 * Implementation of relay control and sensor input handling.
 */

#include "gpio_driver.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

static const char *TAG = "GPIO_DRIVER";

static sensor_callback_t s_sensor_callback = NULL;
static QueueHandle_t s_gpio_evt_queue = NULL;

/* ISR handler for sensor GPIO interrupts */
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    uint32_t gpio_num = (uint32_t)arg;
    xQueueSendFromISR(s_gpio_evt_queue, &gpio_num, NULL);
}

/* Task to handle GPIO events from ISR */
static void gpio_event_task(void *arg)
{
    uint32_t gpio_num;
    ESP_LOGI(TAG, "GPIO event task started");
    for (;;) {
        if (xQueueReceive(s_gpio_evt_queue, &gpio_num, portMAX_DELAY)) {
            ESP_LOGI(TAG, ">>> GPIO[%"PRIu32"] INTERRUPT - state changed <<<", gpio_num);
            if (s_sensor_callback) {
                s_sensor_callback();
            }
        }
    }
}

esp_err_t gpio_driver_init(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "Initializing GPIO driver");
    ESP_LOGI(TAG, "Relay pins - SET: GPIO%d (A0), UNSET: GPIO%d (A1)", GPIO_RELAY_SET, GPIO_RELAY_RESET);
    ESP_LOGI(TAG, "Sensor pins - OPEN: GPIO%d (A2), CLOSE: GPIO%d (A3), BEAM: GPIO%d (A4)",
             GPIO_OPEN_LIMIT, GPIO_CLOSE_LIMIT, GPIO_SAFETY_BEAM);

    /* Configure relay output pins */
    gpio_config_t relay_conf = {
        .pin_bit_mask = (1ULL << GPIO_RELAY_SET) | (1ULL << GPIO_RELAY_RESET),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ret = gpio_config(&relay_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure relay GPIOs: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Ensure relay is in reset state (open) */
    gpio_set_level(GPIO_RELAY_SET, 0);
    gpio_set_level(GPIO_RELAY_RESET, 0);

    /* Configure sensor input pins with pull-ups and interrupts */
    gpio_config_t sensor_conf = {
        .pin_bit_mask = (1ULL << GPIO_OPEN_LIMIT) |
                        (1ULL << GPIO_CLOSE_LIMIT) |
                        (1ULL << GPIO_SAFETY_BEAM),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    ret = gpio_config(&sensor_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure sensor GPIOs: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Create queue for GPIO events */
    s_gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    if (s_gpio_evt_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create GPIO event queue");
        return ESP_ERR_NO_MEM;
    }

    /* Start GPIO event handler task */
    xTaskCreate(gpio_event_task, "gpio_event", 2048, NULL, 10, NULL);

    /* Install GPIO ISR service */
    ret = gpio_install_isr_service(0);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "Failed to install GPIO ISR service: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Add ISR handlers for sensor pins */
    ret = gpio_isr_handler_add(GPIO_OPEN_LIMIT, gpio_isr_handler, (void *)GPIO_OPEN_LIMIT);
    ESP_LOGI(TAG, "ISR handler add GPIO%d: %s", GPIO_OPEN_LIMIT, esp_err_to_name(ret));

    ret = gpio_isr_handler_add(GPIO_CLOSE_LIMIT, gpio_isr_handler, (void *)GPIO_CLOSE_LIMIT);
    ESP_LOGI(TAG, "ISR handler add GPIO%d: %s", GPIO_CLOSE_LIMIT, esp_err_to_name(ret));

    ret = gpio_isr_handler_add(GPIO_SAFETY_BEAM, gpio_isr_handler, (void *)GPIO_SAFETY_BEAM);
    ESP_LOGI(TAG, "ISR handler add GPIO%d: %s", GPIO_SAFETY_BEAM, esp_err_to_name(ret));

    /* Explicitly enable interrupts on sensor pins */
    gpio_intr_enable(GPIO_OPEN_LIMIT);
    gpio_intr_enable(GPIO_CLOSE_LIMIT);
    gpio_intr_enable(GPIO_SAFETY_BEAM);

    ESP_LOGI(TAG, "GPIO driver initialized successfully");
    ESP_LOGI(TAG, "Initial state - Open: %d, Closed: %d, Beam obstructed: %d",
             gpio_driver_is_door_open(),
             gpio_driver_is_door_closed(),
             gpio_driver_is_beam_obstructed());

    return ESP_OK;
}

/* Track relay state */
static bool s_relay_state = false;

void gpio_driver_set_relay(void)
{
    ESP_LOGI(TAG, "Setting relay - pulsing GPIO%d HIGH", GPIO_RELAY_SET);

    /* Pulse SET pin to latch relay closed - use blocking delay like Arduino */
    gpio_set_level(GPIO_RELAY_SET, 1);
    esp_rom_delay_us(10 * 1000);  /* 10ms blocking delay like Arduino */
    gpio_set_level(GPIO_RELAY_SET, 0);

    ESP_LOGI(TAG, "SET pulse complete");
    s_relay_state = true;
}

void gpio_driver_reset_relay(void)
{
    ESP_LOGI(TAG, "Resetting relay - pulsing GPIO%d HIGH", GPIO_RELAY_RESET);

    /* Pulse RESET pin to latch relay open - use blocking delay like Arduino */
    gpio_set_level(GPIO_RELAY_RESET, 1);
    esp_rom_delay_us(10 * 1000);  /* 10ms blocking delay like Arduino */
    gpio_set_level(GPIO_RELAY_RESET, 0);

    ESP_LOGI(TAG, "RESET pulse complete");
    s_relay_state = false;
}

bool gpio_driver_get_relay_state(void)
{
    return s_relay_state;
}

bool gpio_driver_is_door_open(void)
{
    /* Open limit switch is active LOW (pulled to ground when triggered) */
    return gpio_get_level(GPIO_OPEN_LIMIT) == 0;
}

bool gpio_driver_is_door_closed(void)
{
    /* Close limit switch is active LOW (pulled to ground when triggered) */
    return gpio_get_level(GPIO_CLOSE_LIMIT) == 0;
}

bool gpio_driver_is_beam_obstructed(void)
{
    /* Safety beam is active LOW when obstructed (beam broken) */
    return gpio_get_level(GPIO_SAFETY_BEAM) == 0;
}

door_state_t gpio_driver_get_door_state(void)
{
    bool is_open = gpio_driver_is_door_open();
    bool is_closed = gpio_driver_is_door_closed();

    if (is_open && !is_closed) {
        return DOOR_STATE_OPEN;
    } else if (!is_open && is_closed) {
        return DOOR_STATE_CLOSED;
    } else if (!is_open && !is_closed) {
        /* Door is in transit (neither limit reached) */
        return DOOR_STATE_UNKNOWN;
    } else {
        /* Both limits active - error condition */
        ESP_LOGW(TAG, "Invalid state: both limits active");
        return DOOR_STATE_UNKNOWN;
    }
}

void gpio_driver_register_callback(sensor_callback_t callback)
{
    s_sensor_callback = callback;
}
