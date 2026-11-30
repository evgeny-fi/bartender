# LED-only iPad pilot

This procedure checks firmware, Wi-Fi, menu navigation, and EKM014 channel LEDs. **Keep the 12 V pump supply disconnected** and keep the pump motors disconnected from the driver outputs during this pilot.

## Upload

1. Copy `firmware/bartender/config.example.h` to `firmware/bartender/config.h` and set a private Wi-Fi password.
2. Connect the Freenove ESP32-S3 to the computer with a USB-C **data** cable. The ESP32 should be powered only over USB-C; do not connect 12 V.
3. In Arduino IDE select **ESP32S3 Dev Module**, **8 MB flash**, and compile/upload `firmware/bartender/bartender.ino`. The included `partitions.csv` is needed for the 5 MB filesystem partition.
4. Build a LittleFS image from `firmware/bartender/data` with a 4096-byte block, 256-byte page, and size `0x500000`; flash it at `0x300000`.
5. Open the serial monitor at 115200 baud. Confirm it reports all outputs OFF and the access point address `192.168.4.1`.

## Connect the iPad

1. Join the Wi-Fi network named in `config.h`; enter its configured password. If iPadOS says the network has no internet, stay connected to it.
2. Open `http://192.168.4.1` in Safari. The development preview label should disappear after the page sees the ESP32 status endpoint.
3. Open each workspace item and confirm the page loads: Cocktail setup, Pump test, Pump service, Pump calibration, and Wi-Fi & settings.

## Check the EKM014 LEDs

1. Confirm the ESP32 signal leads are still GPIO 1/21/41/42 to EKM014 IN1/IN2/IN3/IN4 and that ESP32/EKM014 grounds are common.
2. Provide only the EKM014 logic supply required by the existing verified wiring. Keep the pump 12 V supply OFF and do not attach pump motors.
3. In **Pump test**, press each **LED test · 1 sec** button. Confirm the corresponding channel indicator lights for about one second, one at a time.
4. In **Pump service**, press and hold **Priming** for one channel. Confirm its indicator lights while held and turns off immediately after release. Repeat with **Reverse Purge** and each channel. Also confirm changing screens stops a held action.
5. In **Pump calibration**, exercise the duration/countdown flow, but do not save a measured flow rate until a real liquid calibration has been performed with the proper pump supply and collection vessel.

If an LED does not follow the selected channel, stop the pilot and verify the signal wiring before any 12 V or pump connection is made.
