#pragma once
#include "PCA9685.hpp"
#include "esp_err.h"

class Servo360
{
public:
    Servo360(PCA9685 *driver, uint8_t channel,
             float neutral_us = 1500.0f,
             float range_us = 400.0f,
             float direction = 1.0f); // +1 normal, -1 reversed

    // speed in [-1.0, 1.0]: -1 backward, 0 stopped, +1 forward
    // Returns ESP_OK on success, error code otherwise
    esp_err_t setSpeed(float speed);

private:
    PCA9685 *drv;
    uint8_t ch;
    float neutral;
    float range;
    float dir; // direction multiplier

    static float clamp(float x);
};
