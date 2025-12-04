#pragma once
#include "Servo360.hpp"
#include "esp_err.h"

class TankDrive
{
public:
    TankDrive(Servo360 *fl, Servo360 *fr,
              Servo360 *rl, Servo360 *rr);

    // forward, turn in [-1, 1]
    // Returns ESP_OK on success, error code otherwise
    esp_err_t move(float forward, float turn);

private:
    Servo360 *mFL, *mFR, *mRL, *mRR;
};
