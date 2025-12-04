#pragma once

#include "driver/i2c.h"
#include "esp_err.h"
#include <cstdint>

class PCA9685
{
public:
    PCA9685(i2c_port_t port, uint8_t address = 0x40);

    // Initialize the chip at a specific frequency (50 Hz for servos)
    esp_err_t init(float freq_hz = 50.0f);

    // Raw PWM: on/off in ticks (0..4095)
    esp_err_t setPWM(uint8_t channel, uint16_t on, uint16_t off);

    // Convenience: pulse in microseconds (e.g., 1000–2000 us)
    esp_err_t setPulseUS(uint8_t channel, float microseconds);

private:
    i2c_port_t i2c_port;
    uint8_t i2c_addr;
    float current_freq_hz{50.0f};

    esp_err_t write8(uint8_t reg, uint8_t val);
    uint8_t calcPrescale(float freq_hz);
};
