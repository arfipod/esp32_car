#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_err.h"

#include "PCA9685.hpp"
#include "Motor360.hpp"
#include "TankDrive.hpp"

static const char *TAG = "MAIN";

#define I2C_PORT I2C_NUM_0
#define I2C_SDA 8
#define I2C_SCL 9
#define I2C_FREQ 400000

// Simple I2C scanner to verify that the PCA9685 is visible on the bus.
static void i2c_scan()
{
    ESP_LOGI(TAG, "Scanning I2C bus...");

    for (uint8_t addr = 1; addr < 127; ++addr)
    {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        // Send address with write bit
        i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
        i2c_master_stop(cmd);

        esp_err_t err = i2c_master_cmd_begin(I2C_PORT, cmd, pdMS_TO_TICKS(20));
        i2c_cmd_link_delete(cmd);

        if (err == ESP_OK)
        {
            ESP_LOGI(TAG, "Found I2C device at 0x%02X", addr);
        }
        // Any other result is treated as "no device"; we don't spam logs.
    }

    ESP_LOGI(TAG, "I2C scan finished.");
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Initializing I2C...");

    i2c_config_t conf{};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = I2C_SDA;
    conf.scl_io_num = I2C_SCL;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = I2C_FREQ;
    conf.clk_flags = 0;

    ESP_ERROR_CHECK(i2c_param_config(I2C_PORT, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT,
                                       I2C_MODE_MASTER,
                                       0, 0, 0));

    // 1) Scan the bus to see if the PCA9685 appears
    i2c_scan();

    // 2) Initialize the PCA9685
    PCA9685 pca(I2C_PORT, 0x40);
    esp_err_t err = pca.init(50.0f); // 50 Hz for servos

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "PCA9685 init failed: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "Check wiring, power, OE pin and I2C address.");
        // Stay here to avoid continuous resets
        while (true)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    Motor360 fl(&pca, 0, 1500.0f, 400.0f, +1.0f); // front-left  normal
    Motor360 fr(&pca, 1, 1500.0f, 400.0f, -1.0f); // front-right reversed
    Motor360 rl(&pca, 2, 1500.0f, 400.0f, +1.0f); // rear-left   normal
    Motor360 rr(&pca, 3, 1500.0f, 400.0f, -1.0f); // rear-right  reversed

    TankDrive drive(&fl, &fr, &rl, &rr);

    // Simple test routine
    ESP_LOGI(TAG, "Stopped for 2s...");
    ESP_ERROR_CHECK(drive.move(0.0f, 0.0f));
    vTaskDelay(pdMS_TO_TICKS(2000));

    ESP_LOGI(TAG, "Moving forward for 2s...");
    ESP_ERROR_CHECK(drive.move(+0.6f, 0.0f));
    vTaskDelay(pdMS_TO_TICKS(2000));

    ESP_LOGI(TAG, "Moving backward for 2s...");
    ESP_ERROR_CHECK(drive.move(-0.6f, 0.0f));
    vTaskDelay(pdMS_TO_TICKS(2000));

    ESP_LOGI(TAG, "Turning left for 2s...");
    ESP_ERROR_CHECK(drive.move(0.0f, +0.6f));
    vTaskDelay(pdMS_TO_TICKS(2000));

    ESP_LOGI(TAG, "Turning right for 2s...");
    ESP_ERROR_CHECK(drive.move(0.0f, -0.6f));
    vTaskDelay(pdMS_TO_TICKS(2000));

    ESP_LOGI(TAG, "Stop.");
    ESP_ERROR_CHECK(drive.move(0.0f, 0.0f));

    ESP_LOGI(TAG, "Test routine completed. System idle.");

    while (true)
    {
        // Idle task - add command processing or telemetry here
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
