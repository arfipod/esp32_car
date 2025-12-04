#include "TankDriver.hpp"

TankDriver::TankDriver(Servo360 &fl, Servo360 &fr,
                       Servo360 &rl, Servo360 &rr)
    : mFL(fl), mFR(fr), mRL(rl), mRR(rr)
{
}

float TankDriver::clamp(float x)
{
    if (x < -1.0f)
        return -1.0f;
    if (x > 1.0f)
        return 1.0f;
    return x;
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

    apply(mFL, left);
    apply(mRL, left);
    apply(mFR, right);
    apply(mRR, right);

    return status;
}
