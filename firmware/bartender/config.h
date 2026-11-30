#pragma once

// Copy this file to config.h and set a unique Wi-Fi password before flashing.
#define POURHOUSE_WIFI_SSID "Pourhouse-Pilot"
#define POURHOUSE_WIFI_PASSWORD "replace-this-password"

// Confirmed by the project owner: ESP32-S3 GPIO 1/21/41/42 -> EKM014 IN1/IN2/IN3/IN4.
#define POURHOUSE_PUMP1_GPIO 1
#define POURHOUSE_PUMP2_GPIO 21
#define POURHOUSE_PUMP3_GPIO 41
#define POURHOUSE_PUMP4_GPIO 42
