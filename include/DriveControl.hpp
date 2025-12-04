#pragma once

#include "IDriver.hpp"
#include "DriveTypes.hpp"

class DriveControl
{
public:
    // Singleton access
    static DriveControl &instance();

    // Creates the queue + task. Must be called once after driver is ready.
    esp_err_t start(IDriver &driver,
                    uint32_t queue_len = 16,
                    UBaseType_t task_priority = 5,
                    uint32_t task_stack_words = 4096);

    // Producers call this to send commands.
    esp_err_t post(const DriveCommand &cmd,
                   TickType_t timeout_ticks = 0);

private:
    DriveControl() = default;

    DriveControl(const DriveControl &) = delete;
    DriveControl &operator=(const DriveControl &) = delete;

    static void task_entry(void *arg);

    IDriver *m_driver{nullptr};
    QueueHandle_t m_queue{nullptr};
    TaskHandle_t m_task{nullptr};
};
