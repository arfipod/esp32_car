#pragma once

#include "esp_err.h"

// Initialize ESP32 as Wi-Fi SoftAP:
//   SSID: ESP32-CAR
//   PASS: 12345678
esp_err_t wifi_init_softap();
