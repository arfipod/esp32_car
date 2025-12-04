#pragma once

#include "esp_err.h"

// Start HTTP server that serves a page with two sliders and
// exposes /drive?f=...&t=...
esp_err_t start_http_joystick_server();
