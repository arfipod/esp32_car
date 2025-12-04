#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <cstdint>

enum class DriveOrigin : uint8_t
{
    Unknown = 0,
    Joystick,
    MissionPlanner,
    Safety,
    TestPattern,
};

struct DriveCommand
{
    float forward;      // [-1, 1]
    float turn;         // [-1, 1]
    DriveOrigin origin; // who sent the command
};
