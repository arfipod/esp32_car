#pragma once

#include "Servo360.hpp"
#include "IDriver.hpp"
#include "esp_err.h"

class TankDriver : public IDriver
{
public:
    TankDriver(Servo360 &fl, Servo360 &fr,
               Servo360 &rl, Servo360 &rr);

    // forward, turn in [-1, 1]
    // Returns ESP_OK on success, error code otherwise
    esp_err_t move(float forward, float turn) override;

private:
    Servo360 &mFL;
    Servo360 &mFR;
    Servo360 &mRL;
    Servo360 &mRR;

    static float clamp(float x);
};
