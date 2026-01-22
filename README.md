# Garage Door Controller

*This project is to mainly test the development strategy used in [this](https://www.youtube.com/watch?v=5DG0-_lseR4) video.*

*An Ubuntu server was set up in Virtualbox, and the Claude agent was installed.
The VM was given access to the ESP USB device, Claude was used with the
`--dangerously-skip-permissions` flag.*

A Zigbee-enabled garage door controller for Home Assistant, built on the ESP32-C6 platform.

## Features

- **Zigbee Home Automation (ZHA)** compatible - works directly with Home Assistant
- **Relay control** - Emulates wall-mounted push button to open/close door
- **Door position sensing** - Reports open and closed states via limit switches
- ~~**Safety beam monitoring** - Detects obstruction in the door path~~
  - see [issue](https://github.com/treychaffin/zigbee_garage_door_controller/issues/1)
- **Latching relay** - Maintains state without continuous power

## Hardware

| Component | Description |
|-----------|-------------|
| [Adafruit ESP32-C6 Feather](https://www.adafruit.com/product/5933) | MCU with Zigbee radio |
| [Latching Mini Relay FeatherWing](https://www.adafruit.com/product/2923) | Push button emulation |
| [Terminal Block Breakout FeatherWing](https://www.adafruit.com/product/2926) | Sensor connections |

Designed for the **Genie Aladdin 1020L** garage door opener, but should work with any opener that has similar terminal connections.

## Zigbee Entities

The device exposes 4 endpoints to Home Assistant:

| Endpoint | Type | Function |
|----------|------|----------|
| 10 | On/Off Switch | Relay control (toggle to activate door) |
| 11 | Binary Input | Door Open sensor |
| 12 | Binary Input | Door Closed sensor |
| 13 | Binary Input | Safety Beam sensor |

## Pin Mapping

| Feather Pin | GPIO | Function |
|-------------|------|----------|
| A0 | GPIO1 | Relay SET |
| A1 | GPIO4 | Relay UNSET |
| A2 | GPIO6 | Open limit switch |
| A3 | GPIO5 | Close limit switch |
| A4 | GPIO3 | Safety beam |

## Quick Start

### 1. Build the Firmware

```bash
# Clone the repository
git clone https://github.com/yourusername/garage_door_controller.git
cd garage_door_controller

# Build with ESP-IDF (or use Dev Container)
idf.py build
```

### 2. Flash the Firmware

```bash
# Replace /dev/ttyACM0 with your serial port
python -m esptool --chip esp32c6 -p /dev/ttyACM0 -b 460800 \
  --before default_reset --after hard_reset write_flash \
  --flash_mode dio --flash_size 2MB --flash_freq 80m \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/garage_door_controller.bin
```

### 3. Pair with Home Assistant

1. Open **Settings** > **Devices & Services** > **ZHA**
2. Click **Add Device**
3. The device will appear as "GarageDoorCtl"

## Documentation

- [SETUP.md](SETUP.md) - Detailed Home Assistant setup and configuration
- [WIRING.md](WIRING.md) - Hardware assembly and wiring diagram
- [FSD.md](FSD.md) - Functional specification document

## Development

This project uses ESP-IDF v5.3+ and includes Dev Container support for VS Code.

### Prerequisites

- Docker Desktop (for Dev Container)
- VS Code with Dev Containers extension
- Or: ESP-IDF v5.3+ installed locally

### Building in Dev Container

1. Open project in VS Code
2. Click "Reopen in Container" when prompted
3. Run `idf.py build` in terminal

## License

MIT License - See LICENSE file for details.
