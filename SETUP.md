# Garage Door Controller - Home Assistant Setup Guide

This guide explains how to set up the Garage Door Controller with Home Assistant
using the Zigbee Home Automation (ZHA) integration.

## Prerequisites

1. **Home Assistant** installed and running
2. **Zigbee Coordinator** supported by ZHA (e.g., ConBee II, SONOFF Zigbee 3.0, etc.)
3. **ZHA Integration** configured in Home Assistant
4. **Garage Door Controller** assembled and wired (see WIRING.md)

## Development Environment Setup

This project uses **Dev Containers** for a fully sandboxed development environment.
All ESP-IDF tools run inside a Docker container, so you don't need to install
ESP-IDF locally.

### Prerequisites (Windows)

1. **Docker Desktop**
   - Download from https://www.docker.com/products/docker-desktop/
   - Install and ensure it's running

2. **VS Code** with extensions:
   - Install VS Code from https://code.visualstudio.com/
   - Open the project folder - VS Code will prompt to install recommended extensions
   - Or manually install: `Remote - Containers`, `ESP-IDF`, `C/C++`

### Opening the Dev Container

1. Open the project folder in VS Code (from the network share)
2. VS Code will detect `.devcontainer/devcontainer.json`
3. Click "Reopen in Container" when prompted (or use Command Palette: `Dev Containers: Reopen in Container`)
4. Wait for the container to build (first time takes a few minutes)
5. Once ready, you'll have a full ESP-IDF environment

## Flashing the Firmware

### 1. Connect the ESP32-C6 Feather

Connect the ESP32-C6 Feather to your Windows machine via USB-C.

Check Device Manager to find the COM port (e.g., `COM3`).

### 2. Build the Firmware (in Dev Container)

In the VS Code terminal (inside the container):

```bash
idf.py build
```

Or use the ESP-IDF extension: click "Build" icon or press `Ctrl+E B`

### 3. Flash the Firmware

#### Option A: Using VS Code ESP-IDF Extension (in Dev Container)

1. Select the COM port (bottom status bar)
2. Click the "Flash" icon or press `Ctrl+E F`

**Note:** For USB passthrough to work in the container, Docker Desktop must have
access to the COM port. You may need to flash from outside the container.

#### Option B: Using esptool (Outside Container - Recommended for Windows)

Open a **regular** PowerShell terminal (not in the container) in the project folder:

```powershell
pip install esptool
python -m esptool --chip esp32c6 -p COM3 -b 460800 ^
  --before default_reset --after hard_reset write_flash ^
  --flash_mode dio --flash_size 2MB --flash_freq 80m ^
  0x0 build/bootloader/bootloader.bin ^
  0x8000 build/partition_table/partition-table.bin ^
  0x10000 build/garage_door_controller.bin
```

Replace `COM3` with your actual COM port.

### 4. Monitor Serial Output

**Outside container (recommended):**
```powershell
python -m serial.tools.miniterm COM3 115200
```

**Inside Dev Container (if USB passthrough works):**
Click the "Monitor" icon or press `Ctrl+E M`

### 5. Verify Boot

You should see output similar to:
```
Garage Door Controller Starting
Hardware: ESP32-C6 Feather
Firmware Version: 1.0.0
Initialize Zigbee stack
Start network steering
```

The device is now ready to join a Zigbee network.

## Adding to Home Assistant (ZHA)

### 1. Open ZHA Integration

1. Go to **Settings** → **Devices & Services**
2. Find **Zigbee Home Automation** and click **Configure**
3. Click **Add Device**

### 2. Put Device in Pairing Mode

The device automatically enters pairing mode on first boot. If it was previously
paired, you can factory reset it by:

1. Press and hold the BOOT button on the ESP32-C6 Feather
2. While holding BOOT, press and release the RESET button
3. Continue holding BOOT for 5 seconds
4. Release BOOT - the device will reset and enter pairing mode

### 3. Complete Pairing

Home Assistant should discover the device as "GarageDoorCtl ESP32C6-GDC-v1.0".

Click to add it. The device will appear with the following entities:
- **Switch** (Endpoint 10) - Controls the relay/garage door (toggle to activate)
- **Binary Input: Door Open** (Endpoint 11) - ON when door is fully open
- **Binary Input: Door Closed** (Endpoint 12) - ON when door is fully closed
- **Binary Input: Safety Beam** (Endpoint 13) - ON when safety beam is obstructed

### 4. Configure Entities

After pairing, you may want to customize the entities:

1. Go to **Settings** → **Devices & Services** → **ZHA**
2. Click on the **GarageDoorCtl** device
3. Click on each entity to rename them:
   - Rename the switch to "Garage Door Relay"
   - Rename the door open binary input to "Garage Door Open"
   - Rename the door closed binary input to "Garage Door Closed"
   - Rename the safety beam binary input to "Garage Safety Beam"

## Creating a Cover Entity (Recommended)

For better Home Assistant integration, create a template cover that properly
represents the garage door as a cover device.

### Add to configuration.yaml

```yaml
cover:
  - platform: template
    covers:
      garage_door:
        device_class: garage
        friendly_name: "Garage Door"
        # Replace with your actual entity IDs from ZHA
        # Uses actual limit switch sensors for accurate state
        value_template: >
          {% if is_state('binary_sensor.garage_door_open', 'on') %}
            open
          {% elif is_state('binary_sensor.garage_door_closed', 'on') %}
            closed
          {% else %}
            opening
          {% endif %}
        open_cover:
          service: switch.turn_on
          target:
            entity_id: switch.garage_door_relay
        close_cover:
          service: switch.turn_off
          target:
            entity_id: switch.garage_door_relay
        stop_cover:
          # Toggling again stops the door mid-travel
          service: switch.toggle
          target:
            entity_id: switch.garage_door_relay
        icon_template: >
          {% if is_state('binary_sensor.garage_door_open', 'on') %}
            mdi:garage-open
          {% elif is_state('binary_sensor.garage_door_closed', 'on') %}
            mdi:garage
          {% else %}
            mdi:garage-alert
          {% endif %}
```

### Restart Home Assistant

After adding the configuration, restart Home Assistant to apply changes.

## Dashboard Card Example

Add a card to your dashboard for easy control:

```yaml
type: vertical-stack
cards:
  - type: button
    entity: cover.garage_door
    name: Garage Door
    icon: mdi:garage
    tap_action:
      action: toggle
    hold_action:
      action: more-info
  - type: entities
    entities:
      - entity: binary_sensor.garage_door_open
        name: Door Open
        icon: mdi:door-open
      - entity: binary_sensor.garage_door_closed
        name: Door Closed
        icon: mdi:door-closed
      - entity: binary_sensor.garage_safety_beam
        name: Safety Beam
        icon: mdi:laser-pointer
```

## Automations

### Example: Close Door at Night

```yaml
automation:
  - alias: "Close Garage Door at Night"
    trigger:
      - platform: time
        at: "22:00:00"
    condition:
      - condition: state
        entity_id: cover.garage_door
        state: "open"
    action:
      - service: cover.close_cover
        target:
          entity_id: cover.garage_door
      - service: notify.mobile_app
        data:
          message: "Garage door was left open and has been closed."
```

### Example: Alert on Safety Beam Obstruction

```yaml
automation:
  - alias: "Garage Safety Beam Alert"
    trigger:
      - platform: state
        entity_id: binary_sensor.garage_safety_beam
        to: "on"
        for:
          minutes: 5
    action:
      - service: notify.mobile_app
        data:
          message: "Garage safety beam has been obstructed for 5 minutes!"
          title: "Garage Alert"
```

## Troubleshooting

### Device Won't Pair

1. Ensure the Zigbee coordinator is in pairing mode
2. Move the device closer to the coordinator (within 10 feet)
3. Factory reset the device and try again
4. Check that Zigbee channel doesn't conflict with WiFi

### Device Shows Offline

1. Check power to the device
2. Check distance from coordinator or nearest Zigbee router
3. Add Zigbee router devices to extend the mesh network

### Door State Not Updating

1. Verify wiring to limit switches
2. Check that limit switches are working (manually test)
3. Look at device logs via serial monitor

### Relay Not Triggering Door

1. Verify wiring to terminals 1 and 2
2. Check relay FeatherWing is properly seated
3. Test relay operation using serial monitor commands

## Serial Monitor Commands

Connect via USB and open serial monitor to see device status.

**VS Code ESP-IDF Extension:** Click "Monitor" icon or `Ctrl+E M`

**Python serial terminal:**
```powershell
python -m serial.tools.miniterm COM3 115200
```

The device logs:
- Zigbee network status
- Door state changes
- Relay operations
- Sensor readings

## Factory Reset

To completely reset the device and clear Zigbee network settings:

1. Hold BOOT button
2. Press and release RESET
3. Continue holding BOOT for 5 seconds
4. Release BOOT

The device will restart in pairing mode with factory defaults.

## LED Indicators (ESP32-C6 Feather)

The onboard NeoPixel LED (if enabled in future firmware) can indicate:
- **Blue blinking** - Searching for network
- **Green solid** - Connected to network
- **Red blinking** - Error condition

## Firmware Updates

To update firmware:

1. Rebuild in the Dev Container:
   ```bash
   idf.py build
   ```
   Or click the "Build" icon in VS Code.

2. Flash using esptool from Windows PowerShell (see Flashing instructions above)

Note: OTA (Over-The-Air) updates are not currently implemented.
