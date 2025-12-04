#pragma once

#include "esp_err.h"

// Generic driving interface (high-level control)
class IDriver
{
public:
    virtual ~IDriver() = default;

    // forward, turn in [-1, 1]
    // Returns ESP_OK on success, error code otherwise
    virtual esp_err_t move(float forward, float turn) = 0;
};
