# Flappy Worker v4

Current worker board for the split-flap display system with direct stepper control and extended character support. Receives display commands from a controller via SerialTransfer and controls a stepper motor directly.

**This worker is actively used. Pair with v2 controller.**

## Hardware

- **Board:** Adafruit ItsyBitsy 32u4 (5V)
- **Platform:** atmelavr
- **Additional:**
  - Stepper motor driver (generic step/dir/reset interface)
  - Hall-effect sensor on pin 5
  - Serial1 connection from controller

### Pin Assignments

| Pin | Function |
|-----|----------|
| 5 | Hall-effect sensor |
| 11 | Motor driver RST (reset/enable) |
| 12 | Motor driver STEP |
| 13 | Motor driver DIR |

**Note:** Pin 13 is shared with LED_BUILTIN. Do not use LED_BUILTIN functions when using this pin for motor direction.

## Features

- Receives messages via SerialTransfer protocol
- Direct stepper motor control (no Tic controller required)
- Hall-effect sensor for position homing
- Extended 52-character alphabet with color support
- Per-character position correction support
- Verbose logging for debugging

## Configuration

Each worker needs to be configured with its position in the display:

```cpp
/******** SET POSITION *******/
#define POSITION 0  // 0-39 for a 40-character display
```

Edit `src/main.cpp` and set `POSITION` to the worker's index in the display (0 = first character, 39 = last character).

## Supported Characters

52-character extended alphabet with color support:

| Characters | Description |
|------------|-------------|
| ` ` (space) | Blank |
| `A-Z` | Uppercase letters |
| `g` | Green square |
| `0-9` | Numbers |
| `r` | Red square |
| `.?-$'#` | Punctuation |
| `y` | Yellow square |
| `p` | Purple square |
| `,!@&` | More punctuation |
| `w` | White square |

## Motor Configuration

| Parameter | Value | Description |
|-----------|-------|-------------|
| `STEP_TIME` | 10,000 us | Pulse duration (affects speed) |
| `FULL_ROTATION_STEPS` | 200 | Steps for one full rotation |
| `HALL_OFFSET_STEPS` | 101 | Steps from hall sensor to first character |
| `MOTOR_DIRECTION` | 1 | Rotation direction (always forward) |

## Building and Flashing

```bash
# Build
pio run

# Upload
pio run --target upload

# Monitor serial output (115200 baud)
pio device monitor
```

## Dependencies

| Library | Version |
|---------|---------|
| powerbroker2/SerialTransfer | ^3.1.2 |
| Wire | - |
| pololu/Tic | ^2.1.1 |
| thijse/ArduinoLog | ^1.1.1 |

## Changes from v3

This version is functionally identical to v3. Use this version for new deployments.

## How It Works

1. Receives a 40-character message and correction array via SerialTransfer
2. Extracts the character at its configured `POSITION`
3. Energizes the stepper motor (RST pin HIGH)
4. Steps motor until off the hall sensor (if already on it)
5. Steps motor until hall sensor triggers (home position)
6. Calculates steps needed to reach target character
7. Steps to target position with correction applied
8. De-energizes motor (RST pin LOW) to save power
