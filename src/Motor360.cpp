// src/Motor360.cpp
#include "Motor360.hpp"
#include "esp_err.h"

Motor360::Motor360(PCA9685 *driver, uint8_t channel,
                   float neutral_us, float range_us,
                   float direction)
    : drv(driver), ch(channel),
      neutral(neutral_us), range(range_us),
      dir(direction)
{
}

float Motor360::clamp(float x)
{
    if (x < -1.0f)
        return -1.0f;
    if (x > 1.0f)
        return 1.0f;
    return x;
}

esp_err_t Motor360::setSpeed(float speed)
{
    if (!drv)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // Apply direction before clamping
    speed = clamp(speed * dir);

    float pulse = neutral + speed * range;

    return drv->setPulseUS(ch, pulse);
}
