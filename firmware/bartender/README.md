# ESP32-S3 pilot firmware

This Arduino sketch serves the browser interface and a small HTTP API from the ESP32 access point. The project is configured for the Freenove FNK0084's 8 MB flash, with a 3 MB app partition and 5 MB LittleFS partition.

Before building, copy `config.example.h` to `config.h` and set a private Wi-Fi password. Confirm the control wiring in `docs/wiring.md`. The firmware's safe startup state is all outputs OFF.

## Build and flash from Codex or a terminal

From the project root:

```sh
firmware/bartender/build_pilot.sh
firmware/bartender/flash_pilot.sh /dev/cu.usbmodemXXXX
```

The build script syncs `visualizations/bartender-ipad-ui.html` and the icon sprites into `data/`, compiles the sketch, and creates `build/littlefs.bin`. The flash script uploads the application/partition table and writes LittleFS at `0x300000`. On macOS, use the ESP32's port shown by `arduino-cli board list` (typically `/dev/cu.usbmodem…` or `/dev/cu.usbserial…`).

Open the serial monitor at 115200 baud and connect the iPad to the configured access point. Browse to `http://192.168.4.1`.

## API

- `GET /api/status` — controller/output state and saved flow rates.
- `POST /api/start?channel=1&ms=1000` — one timed output; maximum 120 seconds.
- `POST /api/hold?channel=1` — hold output with a heartbeat watchdog.
- `POST /api/heartbeat?channel=1` — keeps the hold command alive.
- `POST /api/stop` — all channels off.
- `POST /api/calibration?channel=1&seconds=5&ml=20` — save measured rate in nonvolatile memory.

The hold watchdog stops output if heartbeat is absent for 1 second and caps a hold at 30 seconds. Only one channel may run at a time.
