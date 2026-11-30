#!/bin/sh
set -eu

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 /dev/cu.usbmodemXXXX" >&2
  exit 2
fi

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ARDUINO_CLI_PATH=${ARDUINO_CLI_PATH:-arduino-cli}
ESPTOOL_PATH=${ESPTOOL_PATH:-esptool}
ARDUINO_CONFIG_PATH=${ARDUINO_CONFIG_PATH:-}
PORT_ARG=$1
BUILD_DIR="$SCRIPT_DIR/build"

if [ ! -f "$BUILD_DIR/arduino/bartender.ino.bin" ] || [ ! -f "$BUILD_DIR/littlefs.bin" ]; then
  echo "Build first with build_pilot.sh" >&2
  exit 1
fi

if [ -n "$ARDUINO_CONFIG_PATH" ]; then
  "$ARDUINO_CLI_PATH" --config-file "$ARDUINO_CONFIG_PATH" upload \
    --fqbn 'esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB' \
    --build-path "$BUILD_DIR/arduino" --port "$PORT_ARG" "$SCRIPT_DIR"
else
  "$ARDUINO_CLI_PATH" upload \
    --fqbn 'esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB' \
    --build-path "$BUILD_DIR/arduino" --port "$PORT_ARG" "$SCRIPT_DIR"
fi

"$ESPTOOL_PATH" --chip esp32s3 --port "$PORT_ARG" write-flash --flash-size 8MB 0x300000 "$BUILD_DIR/littlefs.bin"
echo "Flash complete. Open serial monitor at 115200 baud."
