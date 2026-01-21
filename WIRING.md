# Garage Door Controller Wiring Diagram

This document describes how to connect the ESP32-C6 Feather-based controller
to the Genie Aladdin 1020L garage door opener.

## Hardware Components

1. **Adafruit ESP32-C6 Feather** (STEMMA QT) - Main controller
2. **Adafruit Latching Mini Relay FeatherWing** - Push button emulation
3. **Adafruit Terminal Block Breakout FeatherWing** - Sensor connections

## Stack Assembly

Stack the boards in this order (bottom to top):
```
┌─────────────────────────────────┐
│  Latching Mini Relay FeatherWing│  <- Top (relay screw terminals accessible)
├─────────────────────────────────┤
│  ESP32-C6 Feather               │  <- Middle (uses stacking headers)
├─────────────────────────────────┤
│  Terminal Block Breakout        │  <- Bottom (sensor screw terminals)
└─────────────────────────────────┘
```

**Note:** The ESP32-C6 Feather must have **stacking headers** installed so
that pins pass through to the relay FeatherWing on top. The USB-C port on
the ESP32-C6 will be accessible from the side of the assembly.

## Garage Door Opener Terminal Block

The Genie Aladdin 1020L has the following terminals:

```
┌─────────────────────────────────────────────────┐
│              GARAGE DOOR OPENER                 │
│                                                 │
│  ┌───┬───┬───┬───┬───┬───┐                     │
│  │ 1 │ 2 │ 3 │ 4 │ 5 │ 6 │  Terminal Block    │
│  └─┬─┴─┬─┴─┬─┴─┬─┴─┬─┴─┬─┘                     │
│    │   │   │   │   │   │                        │
└────┼───┼───┼───┼───┼───┼────────────────────────┘
     │   │   │   │   │   │
     │   │   │   │   │   └── 6: CLOSE LIMIT
     │   │   │   │   └────── 5: COM (for limits)
     │   │   │   └────────── 4: OPEN LIMIT
     │   │   └────────────── 3: SAFETY BEAM
     │   └────────────────── 2: COM (for push button)
     └────────────────────── 1: PUSH BUTTON
```

## Wiring Connections

### Relay FeatherWing to Garage Door Opener (Push Button)

The latching relay emulates the wall-mounted push button:

```
Relay FeatherWing          Garage Door Opener
─────────────────          ──────────────────
     COM ─────────────────── Terminal 1 (PUSH BUTTON)
     NO  ─────────────────── Terminal 2 (COM)
```

**Note:** The relay FeatherWing's COM and NO (Normally Open) contacts
connect terminals 1 and 2, simulating a button press when the relay closes.

### Terminal Block Breakout to Garage Door Opener (Sensors)

```
Terminal Block Breakout    Garage Door Opener
───────────────────────    ──────────────────
     A2 (GPIO 6) ─────────── Terminal 4 (OPEN LIMIT)
     A3 (GPIO 5) ─────────── Terminal 6 (CLOSE LIMIT)
     A4 (GPIO 3) ─────────── Terminal 3 (SAFETY BEAM)
     GND ─────────────────── Terminal 5 (COM for limits)
```

## Complete Wiring Diagram (ASCII)

```
                           ┌──────────────────────────────────┐
                           │     GENIE ALADDIN 1020L          │
                           │     GARAGE DOOR OPENER           │
                           │                                  │
                           │   1    2    3    4    5    6     │
                           │   │    │    │    │    │    │     │
                           │  PUSH COM BEAM OPEN COM CLOSE    │
                           │  BTN      SENS LIM     LIM       │
                           └───┼────┼────┼────┼────┼────┼─────┘
                               │    │    │    │    │    │
    ┌──────────────────────────┼────┼────┼────┼────┼────┼───────┐
    │                          │    │    │    │    │    │       │
    │  ┌───────────────────────┴────┴─┐  │    │    │    │       │
    │  │   RELAY FEATHERWING (TOP)    │  │    │    │    │       │
    │  │                              │  │    │    │    │       │
    │  │   COM ──────────────(to 1)   │  │    │    │    │       │
    │  │   NO  ──────────────(to 2)   │  │    │    │    │       │
    │  │                              │  │    │    │    │       │
    │  │   SET   A0 (GPIO 1)          │  │    │    │    │       │
    │  │   UNSET A1 (GPIO 4)          │  │    │    │    │       │
    │  └──────────────────────────────┘  │    │    │    │       │
    │                 │                  │    │    │    │       │
    │  ┌──────────────┴───────────────┐  │    │    │    │       │
    │  │   ESP32-C6 FEATHER (MIDDLE)  │  │    │    │    │       │
    │  │   (with stacking headers)    │  │    │    │    │       │
    │  │                              │  │    │    │    │       │
    │  │   USB-C ─── Power & Flashing │  │    │    │    │       │
    │  └──────────────┬───────────────┘  │    │    │    │       │
    │                 │                  │    │    │    │       │
    │  ┌──────────────┴──────────────────┼────┼────┼────┼────┐  │
    │  │   TERMINAL BLOCK (BOTTOM)       │    │    │    │    │  │
    │  │                                 │    │    │    │    │  │
    │  │   A2 (GPIO 6) ──────────────────┼────┼────┘    │    │  │
    │  │   A3 (GPIO 5) ──────────────────┼────┼─────────┼────┘  │
    │  │   A4 (GPIO 3) ──────────────────┘    │         │       │
    │  │   GND ───────────────────────────────┘         │       │
    │  │                                                │       │
    │  └────────────────────────────────────────────────┘       │
    │                                                           │
    │                    CONTROLLER ASSEMBLY                    │
    └───────────────────────────────────────────────────────────┘
```

## GPIO Pin Summary

| GPIO | Pin Label | Function | Direction | Connection |
|------|-----------|----------|-----------|------------|
| 1    | A0        | Relay SET | Output | Relay FeatherWing SET |
| 4    | A1        | Relay UNSET | Output | Relay FeatherWing UNSET |
| 6    | A2        | Open Limit | Input (pull-up) | Terminal 4 |
| 5    | A3        | Close Limit | Input (pull-up) | Terminal 6 |
| 3    | A4        | Safety Beam | Input (pull-up) | Terminal 3 |

## Sensor Signal Behavior

### Limit Switches
- **Active state:** LOW (pulled to ground when triggered)
- **Inactive state:** HIGH (internal pull-up)
- Open limit closes (goes LOW) when door is fully open
- Close limit closes (goes LOW) when door is fully closed

### Safety Beam
- **Active state:** LOW (beam obstructed/broken)
- **Inactive state:** HIGH (beam clear)
- When something blocks the beam, the signal goes LOW

## Power Supply

The ESP32-C6 Feather can be powered via:
1. **USB-C** - Connect to a 5V USB power adapter
2. **LiPo Battery** - Connect to JST connector (optional backup)

**Recommended:** Use a quality 5V/2A USB power adapter for reliable operation.

## Important Notes

1. **Disconnect power** to the garage door opener before making any connections
2. **Double-check all connections** before powering on
3. The relay uses **latching** technology - it holds state without continuous power
4. All sensor inputs use **internal pull-up resistors** - no external resistors needed
5. The COM terminal (5) is shared between the limit switches
6. Keep wiring away from the motor and moving parts

## Wire Recommendations

- Use **22-24 AWG** stranded wire for all connections
- Keep wire runs as short as practical
- Use wire colors consistently:
  - Red: Power/Signal
  - Black: Ground/COM
  - Other colors: Individual sensor connections
