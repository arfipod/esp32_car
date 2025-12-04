#include "ServoRegistry.hpp"

Servo360 *ServoRegistry::s_servos[4] = {nullptr, nullptr, nullptr, nullptr};

void ServoRegistry::init(Servo360 *fl, Servo360 *fr,
                         Servo360 *rl, Servo360 *rr)
{
    s_servos[0] = fl; // FL
    s_servos[1] = fr; // FR
    s_servos[2] = rl; // RL
    s_servos[3] = rr; // RR
}

Servo360 *ServoRegistry::get(std::size_t idx)
{
    if (idx >= 4)
    {
        return nullptr;
    }
    return s_servos[idx];
}
