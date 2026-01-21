# Garage Door Controller Functional Specification Document

This is a functional specification document to be provided to an AI agent as 
instructions for this project. It will likely be modified and updated as testing
progresses.

This project is to create a zigbee device capable of controlling a 
garage door opener

## Zigbee

The zigbee will be controlled and managed using Home Assistant.

The device will be capable of the following:

- Push Button Control
    - the relay can be toggled between set and unset
- Sensing if the door open or close
    - A sensor in zigbee will indicate if door is open
    - A sensor in zigbee will indicate if door is closed
- Sensing if the safety beam is being obstructed
    - A sensor in zigbee will indicate if safety beam is being obstructed

## Garage Door Opener

The garage door opener is a **Aladdin 1020L** model from Genie.

The garage door will be controlled by interfacing with the terminals
on the opener.

terminals:

|#|Label|
|-|-|
|1|PUSH BUTTON|
|2|COM|
|3|SAFETY BEAM|
|4|OPEN LIMIT|
|5|COM|
|6|CLOSE LIMIT|

## Device Hardware

- [Adafruit ESP32-C6 Feather - STEMMA QT](https://www.adafruit.com/product/5933)
    - MCU and Zigbee radio
- [Adafruit Latching Mini Relay FeatherWing](https://www.adafruit.com/product/2923)
    - Relay used to emulate the push button, providing a controllable connection
    between PUSH BUTTON and COM terminals on the garage door controller
- [Assembled Terminal Block Breakout FeatherWing for all Feathers](https://www.adafruit.com/product/2926)
    - Used to provide GPIO connections for the SAFETY BEAM, OPEN LIMIT, and
    CLOSE LIMIT terminals on the garage door controller.

The terminal block featherwing will be on the bottom of the assembly. The ESP32-C6
Feather will have stacking headers and placed on top of the terminal block 
featherwing. Lastly, the relay featherwing will be stacked on top of the ESP32.

## Code

The code will be written for and compiled using ESP-IDF. This project will be 
developed and compiled on a VM using AI. The project folder will be set up as a
network share where it will be opened and flashed to the ESP from a windows 
machine using VS code.

VS code extensions will be specified in the .vscode/extensions.json file.

Software requirements will use "Dev Containers", utilizing Docker to create a 
fully sandboxed development environment.

## Wiring Diagram

### Relay FeatherWing Solder Jumpers

The Adafruit Latching Mini Relay FeatherWing requires soldering jumpers to
connect the SET and RESET signals to GPIO pins. On the back of the relay
FeatherWing, solder the following jumpers:

| Jumper Pad | Connect To |
|------------|------------|
| SET        | A0         |
| UNSET      | A1         |

### Terminal Block FeatherWing Connections

The Terminal Block Breakout FeatherWing provides screw terminals for GPIO
connections. Connect wires from the garage door opener terminals to:

| Garage Door Terminal | FeatherWing Pin | Notes |
|---------------------|-----------------|-------|
| PUSH BUTTON (1)     | Relay NO        | Normally Open contact |
| COM (2)             | Relay COM       | Common for relay |
| SAFETY BEAM (3)     | A4              | Input, active low |
| OPEN LIMIT (4)      | A2              | Input, active low |
| COM (5)             | GND             | Common ground for inputs |
| CLOSE LIMIT (6)     | A3              | Input, active low |

### GPIO Pin Mapping (ESP32-C6 Feather)

| Feather Pin | ESP32-C6 GPIO | Function |
|-------------|---------------|----------|
| A0          | GPIO1         | Relay SET (latch closed) |
| A1          | GPIO4         | Relay UNSET (latch open) |
| A2          | GPIO6         | Open limit switch input |
| A3          | GPIO5         | Close limit switch input |
| A4          | GPIO3         | Safety beam input |

### Wiring Notes

- The relay provides dry contact closure between NO (Normally Open) and COM
- Limit switches and safety beam use active-low logic (connected to COM/GND when active)
- Internal pull-up resistors are enabled on input pins A2, A3, and A4

## Setup instructions

This project will require the creation of setup instructions, explaining how to
set up the device with the Zigbee Home Automation integration in Home
Assistant.

### Zigbee Endpoints

| Endpoint | Cluster | Function |
|----------|---------|----------|
| 10       | On/Off  | Relay control (toggle to activate garage door) |
| 11       | Binary Input | Door Open sensor (ON when door fully open) |
| 12       | Binary Input | Door Closed sensor (ON when door fully closed) |
| 13       | Binary Input | Safety Beam sensor (ON when beam obstructed) |

See SETUP.md for detailed Home Assistant configuration instructions.