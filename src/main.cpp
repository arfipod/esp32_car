#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_err.h"

#include "PCA9685.hpp"
#include "Servo360.hpp"
#include "TankDriver.hpp"
#include "IDriver.hpp"
#include "DriveControl.hpp"
#include "DriveTypes.hpp"
#include "WifiAP.hpp"
#include "HttpJoystickServer.hpp"
#include "ServoRegistry.hpp"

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

    // 1) Initialize PCA9685
    PCA9685 pca9685(I2C_PORT, 0x40);
    esp_err_t err = pca9685.init(50.0f); // 50 Hz for servos

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "PCA9685 init failed: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "Check wiring, power, OE pin and I2C address.");
        while (true)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    // 2) Create servos (neutral might need small per-servo tuning later)
    Servo360 fl(&pca9685, 0, 1575.0f, 400.0f, +1.0f); // front-left  normal
    Servo360 fr(&pca9685, 1, 1575.0f, 400.0f, -1.0f); // front-right reversed
    Servo360 rl(&pca9685, 2, 1575.0f, 400.0f, +1.0f); // rear-left   normal
    Servo360 rr(&pca9685, 3, 1575.0f, 400.0f, -1.0f); // rear-right  reversed

    // Register servos for the calibration web interface
    ServoRegistry::init(&fl, &fr, &rl, &rr);

    // 3) High-level driver
    TankDriver tank(fl, fr, rl, rr);

    // 4) Start DriveControl task (queue + consumer)
    DriveControl &bus = DriveControl::instance();
    ESP_ERROR_CHECK(bus.start(tank, 16, 5, 4096));

    // 5) Initialize Wi-Fi AP
    ESP_ERROR_CHECK(wifi_init_softap());

    // 6) Start HTTP joystick server (producer)
    ESP_ERROR_CHECK(start_http_joystick_server());

    ESP_LOGI(TAG,
             "System ready. Connect to SSID 'ESP32-CAR' (pass: 12345678) "
             "and open http://192.168.4.1/ (or /calib for calibration)");

    // Idle loop; everything else runs in tasks
    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
