#pragma once
#include "Motor360.hpp"
#include "esp_err.h"

class TankDrive
{
public:
    TankDrive(Motor360 *fl, Motor360 *fr,
              Motor360 *rl, Motor360 *rr);

    // forward, turn in [-1, 1]
    // Returns ESP_OK on success, error code otherwise
    esp_err_t move(float forward, float turn);

private:
    Motor360 *mFL;
    Motor360 *mFR;
    Motor360 *mRL;
    Motor360 *mRR;
};
