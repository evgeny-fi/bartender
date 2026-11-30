# Hardware baseline

## Confirmed selections

| Component | Selection |
|---|---|
| Controller | Freenove FNK0084 ESP32-S3 (8 MB flash, 8 MB PSRAM) |
| Driver | Electrokit EKM014, four-channel low-side MOSFET module |
| Pumps | Four Kamoer NKP 12 V DC peristaltic pumps |
| iPad interface | ESP32-hosted Wi-Fi access point and browser page |

## Confirmed channel wiring

| EKM014 input | ESP32-S3 GPIO | Ingredient |
|---|---:|---|
| IN1 | GPIO 1 | Rum |
| IN2 | GPIO 21 | Gin |
| IN3 | GPIO 41 | Orange juice |
| IN4 | GPIO 42 | Blue Curaçao syrup |

This mapping was confirmed by the owner from the existing working bench setup. Recheck the actual cable labels before changing any connection.

## Power and bench safety

- ESP32 is powered by USB-C. Use a data cable for programming and serial monitoring.
- Keep the 12 V pump supply disconnected for the LED-only Wi-Fi pilot.
- The EKM014 needs the logic supply and common ground required by the existing verified wiring for its input indicators to work.
- Never apply 12 V to an ESP32 5 V, 3.3 V, or GPIO pin.
- Before using liquid, verify pump direction, tubing, fuses, measured flow, and a physical way to disconnect pump power.
