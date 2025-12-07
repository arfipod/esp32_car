#include "DriveControl.hpp"
#include "esp_log.h"
#include <inttypes.h>

static const char *TAG_DRIVE = "DriveControl";

namespace
{
const char *origin_to_string(DriveOrigin origin)
{
    switch (origin)
    {
    case DriveOrigin::Joystick:
        return "Joystick";
    case DriveOrigin::MissionPlanner:
        return "MissionPlanner";
    case DriveOrigin::Safety:
        return "Safety";
    case DriveOrigin::TestPattern:
        return "TestPattern";
    default:
        return "Unknown";
    }
}
} // namespace

DriveControl &DriveControl::instance()
{
    static DriveControl inst;
    return inst;
}

esp_err_t DriveControl::start(IDriver &driver,
                              uint32_t queue_len,
                              UBaseType_t task_priority,
                              uint32_t task_stack_words)
{
    if (m_task != nullptr || m_queue != nullptr)
    {
        ESP_LOGE(TAG_DRIVE, "DriveControl already started");
        return ESP_ERR_INVALID_STATE;
    }

    m_driver = &driver;

    m_queue = xQueueCreate(queue_len, sizeof(DriveCommand));
    if (m_queue == nullptr)
    {
        ESP_LOGE(TAG_DRIVE, "Failed to create drive queue");
        return ESP_ERR_NO_MEM;
    }

    BaseType_t ok = xTaskCreate(
        &DriveControl::task_entry,
        "DriveTask",
        task_stack_words,
        this,
        task_priority,
        &m_task);

    if (ok != pdPASS)
    {
        ESP_LOGE(TAG_DRIVE, "Failed to create drive task");
        vQueueDelete(m_queue);
        m_queue = nullptr;
        return ESP_FAIL;
    }

    ESP_LOGI(TAG_DRIVE,
             "DriveControl started (queue len=%" PRIu32 ")",
             queue_len);
    return ESP_OK;
}

esp_err_t DriveControl::post(const DriveCommand &cmd,
                             TickType_t timeout_ticks)
{
    if (m_queue == nullptr)
    {
        return ESP_ERR_INVALID_STATE;
    }

    BaseType_t ok = xQueueSend(m_queue, &cmd, timeout_ticks);
    if (ok != pdPASS)
    {
        ESP_LOGW(TAG_DRIVE,
                 "Drive command queue full, dropping command");
        return ESP_FAIL;
    }
    return ESP_OK;
}

void DriveControl::task_entry(void *arg)
{
    auto *self = static_cast<DriveControl *>(arg);

    ESP_LOGI(TAG_DRIVE, "Drive task started");

    DriveCommand cmd{};
    while (true)
    {
        if (xQueueReceive(self->m_queue, &cmd, portMAX_DELAY) == pdTRUE)
        {
            if (self->m_driver == nullptr)
            {
                ESP_LOGE(TAG_DRIVE,
                         "No driver attached, ignoring command");
                continue;
            }

            ESP_LOGI(TAG_DRIVE,
                     "Cmd from %s: forward=%.2f, turn=%.2f",
                     origin_to_string(cmd.origin), cmd.forward, cmd.turn);

            esp_err_t err = self->m_driver->move(cmd.forward, cmd.turn);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG_DRIVE,
                         "Driver move failed: %s",
                         esp_err_to_name(err));
            }
        }
    }
}
