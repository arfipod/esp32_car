#pragma once

#include "Servo360.hpp"
#include <cstddef>

// Simple global registry for the 4 servos.
// Indices:
//
//   0 -> Front-Left (FL)
//   1 -> Front-Right (FR)
//   2 -> Rear-Left (RL)
//   3 -> Rear-Right (RR)
//
class ServoRegistry
{
public:
    static void init(Servo360 *fl, Servo360 *fr,
                     Servo360 *rl, Servo360 *rr);

    static Servo360 *get(std::size_t idx);

private:
    static Servo360 *s_servos[4];
};
