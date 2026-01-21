/*
 * GPIO Driver for Garage Door Controller
 *
 * Handles relay control and sensor inputs for the garage door system.
 * Hardware: Adafruit ESP32-C6 Feather with Latching Mini Relay FeatherWing
 * and Terminal Block Breakout FeatherWing.
 */

#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * GPIO Pin Assignments for Adafruit ESP32-C6 Feather
 *
 * ESP32-C6 Feather Analog Pin to GPIO Mapping (from Adafruit PrettyPins PDF):
 *   A0 = GPIO1,  A1 = GPIO4,  A2 = GPIO6
 *   A3 = GPIO5,  A4 = GPIO3,  A5 = GPIO2
 *
 * Relay FeatherWing:
 *   - SET pin: Pulse HIGH to close relay (connect PUSH BUTTON to COM)
 *   - UNSET pin: Pulse HIGH to open relay (disconnect PUSH BUTTON from COM)
 *
 * Terminal Block Breakout (sensor inputs):
 *   - OPEN_LIMIT: LOW when door is fully open (active low, pulled up)
 *   - CLOSE_LIMIT: LOW when door is fully closed (active low, pulled up)
 *   - SAFETY_BEAM: LOW when beam is obstructed (active low, pulled up)
 */
#define GPIO_RELAY_SET      1   /* A0 - Relay SET (latch closed) */
#define GPIO_RELAY_RESET    4   /* A1 - Relay UNSET (latch open) */
#define GPIO_OPEN_LIMIT     6   /* A2 - Open limit switch input */
#define GPIO_CLOSE_LIMIT    5   /* A3 - Close limit switch input */
#define GPIO_SAFETY_BEAM    3   /* A4 - Safety beam input */

/* Relay pulse duration in milliseconds */
#define RELAY_PULSE_MS      100

/* Force operation hold time in milliseconds (10 seconds per FSD) */
#define FORCE_HOLD_TIME_MS  10000

/* Door states */
typedef enum {
    DOOR_STATE_UNKNOWN = 0,
    DOOR_STATE_OPEN,
    DOOR_STATE_CLOSED,
    DOOR_STATE_OPENING,
    DOOR_STATE_CLOSING,
    DOOR_STATE_STOPPED
} door_state_t;

/* Sensor callback function type */
typedef void (*sensor_callback_t)(void);

/**
 * @brief Initialize GPIO driver
 *
 * Configures relay outputs and sensor inputs with appropriate
 * pull-ups and interrupt handlers.
 *
 * @return ESP_OK on success
 */
esp_err_t gpio_driver_init(void);

/**
 * @brief Set the relay (close contact)
 *
 * Latches the relay closed, connecting PUSH BUTTON to COM.
 */
void gpio_driver_set_relay(void);

/**
 * @brief Reset the relay (open contact)
 *
 * Latches the relay open, disconnecting PUSH BUTTON from COM.
 */
void gpio_driver_reset_relay(void);

/**
 * @brief Get relay state
 *
 * @return true if relay is set (closed), false if reset (open)
 */
bool gpio_driver_get_relay_state(void);

/**
 * @brief Check if door is at open limit
 *
 * @return true if door is fully open
 */
bool gpio_driver_is_door_open(void);

/**
 * @brief Check if door is at close limit
 *
 * @return true if door is fully closed
 */
bool gpio_driver_is_door_closed(void);

/**
 * @brief Check if safety beam is obstructed
 *
 * @return true if beam is obstructed (blocked)
 */
bool gpio_driver_is_beam_obstructed(void);

/**
 * @brief Get current door state based on limit switches
 *
 * @return Current door state
 */
door_state_t gpio_driver_get_door_state(void);

/**
 * @brief Register callback for sensor state changes
 *
 * @param callback Function to call when any sensor changes state
 */
void gpio_driver_register_callback(sensor_callback_t callback);

#ifdef __cplusplus
}
#endif
