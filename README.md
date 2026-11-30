# Pourhouse

ESP32-S3 Wi-Fi cocktail dispenser operated from an iPad browser.

## Pilot status

The pilot firmware serves the cocktail interface from the ESP32 access point and controls the four EKM014 inputs. It supports timed single-channel output, automatic sequential pours using measured pump rates, calibration storage, pump LED checks, and press-and-hold priming/reverse purge. Outputs are OFF at boot. Timed runs stop automatically; hold-to-run service actions stop when the browser releases the control and when the firmware heartbeat watchdog expires.

The pilot is intended to be tested first with the 12 V pump supply disconnected. That verifies Wi-Fi, page navigation, and EKM014 channel indicator LEDs without running the pumps. It is not a finished production release: calibrate with liquid, then confirm stop/reset behavior and physical emergency power isolation before serving drinks.

## Hardware

- Controller: Freenove FNK0084 ESP32-S3, 8 MB flash and 8 MB PSRAM.
- Driver: Electrokit EKM014 four-channel MOSFET module.
- User-confirmed signal wiring: ESP32 GPIO 1/21/41/42 → EKM014 IN1/IN2/IN3/IN4.
- The controller is powered by USB-C. Keep the 12 V pump supply disconnected for the LED-only pilot. Never connect 12 V to an ESP32 pin.

See [the pilot test guide](docs/pilot-test.md) before powering the driver or uploading firmware.

## Project layout

- `firmware/bartender/` — Arduino sketch, custom 8 MB flash partition table, and LittleFS web bundle.
- `visualizations/` — editable UI source and visual assets.
- `docs/` — pilot steps and firmware/API notes.
- `pump_sequential_test/` — earlier USB-serial LED/pump bench test sketch.

## Wi-Fi

Copy `firmware/bartender/config.example.h` to `config.h`, then set a unique WPA2 password of at least 8 characters. `config.h` is ignored by Git and must not be published. After flashing, connect the iPad to the configured Pourhouse access point and open `http://192.168.4.1`.

## Build and flash

Select **ESP32S3 Dev Module**, set **Flash Size: 8MB**, and use the included `firmware/bartender/partitions.csv`. The custom layout reserves 3 MB for the application and 5 MB for LittleFS.

Compile the sketch with Arduino IDE or Arduino CLI, then upload the LittleFS filesystem image to offset `0x300000`. LittleFS contains `index.html` and the two ingredient icon sprite sheets. The interface source of truth is `visualizations/bartender-ipad-ui.html`; copy it into `firmware/bartender/data/index.html` before rebuilding the filesystem image.

## Safety behavior

- GPIOs are initialized LOW; no pump runs at startup.
- Firmware permits only one active output.
- Timed channel commands are limited to 120 seconds.
- Hold mode requires a browser heartbeat every 1 second and stops after 30 seconds maximum.
- The browser sends STOP on release and when leaving the page.
- Firmware STOP is not a replacement for a physical way to disconnect pump power.
