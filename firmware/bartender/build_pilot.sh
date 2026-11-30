#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
ARDUINO_CLI_PATH=${ARDUINO_CLI_PATH:-arduino-cli}
MKLITTLEFS_PATH=${MKLITTLEFS_PATH:-mklittlefs}
ARDUINO_CONFIG_PATH=${ARDUINO_CONFIG_PATH:-}
BUILD_DIR="$SCRIPT_DIR/build"

if [ ! -f "$SCRIPT_DIR/config.h" ]; then
  cp "$SCRIPT_DIR/config.example.h" "$SCRIPT_DIR/config.h"
  echo "Created config.h from the example. Set a private Wi-Fi password, then rerun this script."
  exit 1
fi

mkdir -p "$SCRIPT_DIR/data/assets" "$BUILD_DIR"
cp "$PROJECT_ROOT/visualizations/bartender-ipad-ui.html" "$SCRIPT_DIR/data/index.html"
cp "$PROJECT_ROOT/visualizations/assets/ingredient-icon-tiles.png" "$SCRIPT_DIR/data/assets/"
cp "$PROJECT_ROOT/visualizations/assets/ingredient-icon-addons.png" "$SCRIPT_DIR/data/assets/"

if [ -n "$ARDUINO_CONFIG_PATH" ]; then
  "$ARDUINO_CLI_PATH" --config-file "$ARDUINO_CONFIG_PATH" compile \
    --fqbn 'esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB' \
    --build-property build.partitions=custom \
    --build-path "$BUILD_DIR/arduino" "$SCRIPT_DIR"
else
  "$ARDUINO_CLI_PATH" compile \
    --fqbn 'esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB' \
    --build-property build.partitions=custom \
    --build-path "$BUILD_DIR/arduino" "$SCRIPT_DIR"
fi

"$MKLITTLEFS_PATH" -c "$SCRIPT_DIR/data" -b 4096 -p 256 -s 0x500000 "$BUILD_DIR/littlefs.bin"
echo "Build complete. App binary and build/littlefs.bin are ready to flash."
