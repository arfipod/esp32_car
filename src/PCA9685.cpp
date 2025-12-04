#include "PCA9685.hpp"
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "PCA9685";

#define MODE1 0x00
#define MODE2 0x01
#define LED0_ON_L 0x06
#define PRE_SCALE 0xFE

#define OSC_CLOCK 25000000.0f // 25 MHz internal oscillator

PCA9685::PCA9685(i2c_port_t port, uint8_t address)
    : i2c_port(port), i2c_addr(address) {}

uint8_t PCA9685::calcPrescale(float freq_hz)
{
    float prescaleval = (OSC_CLOCK / (4096.0f * freq_hz)) - 1.0f;
    if (prescaleval < 3.0f)
        prescaleval = 3.0f;
    if (prescaleval > 255.0f)
        prescaleval = 255.0f;
    return static_cast<uint8_t>(prescaleval + 0.5f);
}

esp_err_t PCA9685::write8(uint8_t reg, uint8_t val)
{
    uint8_t data[2] = {reg, val};
    esp_err_t err = i2c_master_write_to_device(
        i2c_port, i2c_addr,
        data, sizeof(data),
        pdMS_TO_TICKS(50)); // slightly longer timeout

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "write8 reg 0x%02X val 0x%02X -> %s",
                 reg, val, esp_err_to_name(err));
    }

    return err;
}

esp_err_t PCA9685::init(float freq_hz)
{
    ESP_LOGI(TAG, "Initializing PCA9685 at %.2f Hz (addr 0x%02X)",
             freq_hz, i2c_addr);

    esp_err_t err;

    // Reset
    err = write8(MODE1, 0x00);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to write MODE1 reset");
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(10));

    uint8_t prescale = calcPrescale(freq_hz);
    ESP_LOGI(TAG, "Calculated prescale: %u", prescale);

    // Sleep to change prescaler
    err = write8(MODE1, 0x10); // Sleep
    if (err != ESP_OK)
    {
        return err;
    }

    err = write8(PRE_SCALE, prescale);
    if (err != ESP_OK)
    {
        return err;
    }
    // Wake + auto-increment
    err = write8(MODE1, 0xA0); // Restart + Auto-Increment
    if (err != ESP_OK)
    {
        return err;
    }
    err = write8(MODE2, 0x04); // Totem-pole outputs
    if (err != ESP_OK)
    {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
    {
        return ESP_OK;
    }
}

esp_err_t PCA9685::setPWM(uint8_t channel, uint16_t on, uint16_t off)
{
    uint8_t reg = LED0_ON_L + 4 * channel;
    uint8_t data[5];
    data[0] = reg;
    data[1] = on & 0xFF;
    data[2] = (on >> 8) & 0x0F;
    data[3] = off & 0xFF;
    data[4] = (off >> 8) & 0x0F;

    esp_err_t err = i2c_master_write_to_device(
        i2c_port, i2c_addr,
        data, sizeof(data),
        pdMS_TO_TICKS(50));

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "setPWM ch %u -> %s", channel, esp_err_to_name(err));
    }

    return err;
}

esp_err_t PCA9685::setPulseUS(uint8_t channel, float microseconds)
{
    // For 50 Hz → period = 20 ms → 20,000 µs.
    // 4096 ticks → ~4.8828 µs/tick.
    // NOTE: currently assumes 50 Hz; if you change the frequency,
    //       you should also store it and recompute this.
    float tick_length_us = 1000000.0f / (50.0f * 4096.0f);
    uint16_t ticks = static_cast<uint16_t>(microseconds / tick_length_us + 0.5f);
    if (ticks > 4095)
    {
        ticks = 4095;
    }

    esp_err_t result = setPWM(channel, 0, ticks);
    return result;
}
