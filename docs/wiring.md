# Wiring notes

This records the owner-confirmed control-signal assignment and power topology. Follow the labels on the physical EKM014 board and the verified project wiring.

## ESP32 to EKM014 control signals

| ESP32-S3 pin | EKM014 input |
|---:|---|
| GPIO 1 | IN1 / CH1 |
| GPIO 21 | IN2 / CH2 |
| GPIO 41 | IN3 / CH3 |
| GPIO 42 | IN4 / CH4 |
| GND | Logic GND |

## Channel assignment

| Channel | Ingredient |
|---|---|
| CH1 | Rum |
| CH2 | Gin |
| CH3 | Orange juice |
| CH4 | Blue Curaçao syrup |

## Pilot power state

For the LED-only test, connect the ESP32 to USB-C, keep the 12 V pump supply OFF, and leave pump motors disconnected. The EKM014 logic supply and ESP32 ground reference still need to follow the verified board wiring. The firmware starts with all four outputs OFF.

For normal operation, use a properly fused 12 V source on the EKM014 motor-supply input. Do not treat the low-side channel terminals as permanent ground, and do not connect 12 V to ESP32 pins.
