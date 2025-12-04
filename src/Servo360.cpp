#include "Servo360.hpp"
#include "esp_log.h"

static const char *TAG_SERVO = "Servo360";

Servo360::Servo360(PCA9685 *driver,
                   uint8_t channel,
                   float neutral_us,
                   float range_us,
                   float direction)
    : drv(driver),
      ch(channel),
      neutral(neutral_us),
      range(range_us),
      dir(direction)
{
    if (drv == nullptr)
    {
        ESP_LOGE(TAG_SERVO,
                 "Constructor received nullptr driver (ch %u)",
                 channel);
    }
}

float Servo360::clamp(float x)
{
    if (x < -1.0f)
        return -1.0f;
    if (x > 1.0f)
        return 1.0f;
    return x;
}

esp_err_t Servo360::setSpeed(float speed)
{
    if (!drv)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // Clamp and apply direction
    speed = clamp(speed) * dir;

    // -1 → neutral - range, +1 → neutral + range
    float pulse = neutral + speed * range;

    return drv->setPulseUS(ch, pulse);
}

esp_err_t Servo360::setRawPulseUS(float microseconds)
{
    if (!drv)
    {
        return ESP_ERR_INVALID_ARG;
    }

    // Here we do NOT apply neutral or range, it's direct for calibration
    return drv->setPulseUS(ch, microseconds);
}
