#include "TankDrive.hpp"
#include "Servo360.hpp"

TankDrive::TankDrive(Servo360 *fl, Servo360 *fr,
                     Servo360 *rl, Servo360 *rr)
    : mFL(fl), mFR(fr), mRL(rl), mRR(rr) {}

esp_err_t TankDrive::move(float forward, float turn)
{
    // Classic differential drive kinematics
    float left = forward + turn;
    float right = forward - turn;

    // Clamp values to [-1, 1]
    if (left < -1.0f)
    {
        left = -1.0f;
    }
    if (left > 1.0f)
    {
        left = 1.0f;
    }
    if (right < -1.0f)
    {
        right = -1.0f;
    }
    if (right > 1.0f)
    {
        right = 1.0f;
    }
    esp_err_t err = ESP_OK;
    err |= mFL->setSpeed(left);
    err |= mRL->setSpeed(left);
    err |= mFR->setSpeed(right);
    err |= mRR->setSpeed(right);

    return err;
}
