#include "TankDriver.hpp"

#include <array>
#include <algorithm>

TankDriver::TankDriver(Servo360 &fl, Servo360 &fr,
                       Servo360 &rl, Servo360 &rr)
    : mFL(fl), mFR(fr), mRL(rl), mRR(rr)
{
}

float TankDriver::clamp(float x)
{
    return std::clamp(x, -1.0f, 1.0f);
}

esp_err_t TankDriver::move(float forward, float turn)
{
    // Classic differential drive kinematics
    float left = clamp(forward + turn);
    float right = clamp(forward - turn);

    esp_err_t status = ESP_OK;

    auto apply = [&](Servo360 &s, float speed)
    {
        esp_err_t err = s.setSpeed(speed);
        if (status == ESP_OK && err != ESP_OK)
        {
            status = err;
        }
    };

    for (Servo360 *servo : std::array<Servo360 *, 2>{&mFL, &mRL})
    {
        apply(*servo, left);
    }

    for (Servo360 *servo : std::array<Servo360 *, 2>{&mFR, &mRR})
    {
        apply(*servo, right);
    }

    return status;
}
