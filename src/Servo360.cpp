#include "Servo360.hpp"
#include "esp_err.h"

Servo360::Servo360(PCA9685 *driver, uint8_t channel,
                   float neutral_us, float range_us,
                   float direction)
    : drv(driver), ch(channel), neutral(neutral_us), range(range_us), dir(direction)
{
}

float Servo360::clamp(float x)
{
    if (x < -1.0f)
    {
        return -1.0f;
    }
    if (x > 1.0f)
    {
        return 1.0f;
    }
    return x;
}

esp_err_t Servo360::setSpeed(float speed)
{
    if (!drv)
    {
        return ESP_ERR_INVALID_ARG;
    }

    speed = clamp(speed);

    // apply direction multiplier (allows reversing servo direction)
    speed *= dir;

    // -1 → neutral - range, +1 → neutral + range
    // Convert normalized speed to pulse width in microseconds
    float pulse = neutral + speed * range;

    esp_err_t result = drv->setPulseUS(ch, pulse);

    return result;
}
