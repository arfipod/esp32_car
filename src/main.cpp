// Basic blink in ESP-IDF for Wemos LOLIN S2 Mini in C++17

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define BLINK_GPIO GPIO_NUM_15 // Onboard LED for Wemos S2 Mini
#define BLINK_DELAY_MS 500     // Blink delay in milliseconds

extern "C" void app_main(void)
{
    // Reset and configure the GPIO pin for output
    gpio_reset_pin(BLINK_GPIO);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);

    while (true)
    {
        // Turn the LED on
        gpio_set_level(BLINK_GPIO, 1);
        vTaskDelay(pdMS_TO_TICKS(BLINK_DELAY_MS));

        // Turn the LED off
        gpio_set_level(BLINK_GPIO, 0);
        vTaskDelay(pdMS_TO_TICKS(BLINK_DELAY_MS));
    }
}
