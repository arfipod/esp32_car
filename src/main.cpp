#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_err.h"

#include "PCA9685.hpp"
#include "Servo360.hpp"
#include "TankDrive.hpp"

static const char *TAG = "MAIN";

#define I2C_PORT I2C_NUM_0
#define I2C_SDA 8
#define I2C_SCL 9
#define I2C_FREQ 400000 // 400 kHz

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

    // 1) Initialize the PCA9685
    PCA9685 pca9685(I2C_PORT, 0x40);
    esp_err_t err = pca9685.init(50.0f); // 50 Hz for servos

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

    Servo360 fl(&pca9685, 0, 1500.0f, 500.0f, +1.0f); // front-left  normal
    Servo360 fr(&pca9685, 1, 1500.0f, 500.0f, -1.0f); // front-right reversed
    Servo360 rl(&pca9685, 2, 1500.0f, 500.0f, +1.0f); // rear-left   normal
    Servo360 rr(&pca9685, 3, 1500.0f, 500.0f, -1.0f); // rear-right  reversed

    TankDrive drive(&fl, &fr, &rl, &rr);

    // Simple test routine
    ESP_LOGI(TAG, "Stopped for 2s...");
    ESP_ERROR_CHECK(drive.move(0.0f, 0.0f));
    vTaskDelay(pdMS_TO_TICKS(2000));

    while (true)
    {
        // forward
        ESP_LOGI(TAG, "Moving forward for 2s...");
        ESP_ERROR_CHECK(drive.move(+1.0f, 0.0f));
        vTaskDelay(pdMS_TO_TICKS(2000));

        // left
        ESP_LOGI(TAG, "Turning left for 2s...");
        ESP_ERROR_CHECK(drive.move(0.0f, +1.0f));
        vTaskDelay(pdMS_TO_TICKS(2000));

        // right
        ESP_LOGI(TAG, "Turning right for 2s...");
        ESP_ERROR_CHECK(drive.move(0.0f, -1.0f));
        vTaskDelay(pdMS_TO_TICKS(2000));

        // backward
        ESP_LOGI(TAG, "Moving backward for 2s...");
        ESP_ERROR_CHECK(drive.move(-1.0f, 0.0f));
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    while (true)
    {
        // Idle task - add command processing or telemetry here
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
