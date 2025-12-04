#include "WifiAP.hpp"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include <cstring>

static const char *TAG_WIFI = "WifiAP";

static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_AP_START)
    {
        ESP_LOGI(TAG_WIFI, "SoftAP started");
    }
    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_AP_STACONNECTED)
    {
        auto *event = (wifi_event_ap_staconnected_t *)event_data;
        const uint8_t *m = event->mac;
        ESP_LOGI(TAG_WIFI,
                 "Client connected: %02X:%02X:%02X:%02X:%02X:%02X",
                 m[0], m[1], m[2], m[3], m[4], m[5]);
    }
    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_AP_STADISCONNECTED)
    {
        auto *event = (wifi_event_ap_stadisconnected_t *)event_data;
        const uint8_t *m = event->mac;
        ESP_LOGI(TAG_WIFI,
                 "Client disconnected: %02X:%02X:%02X:%02X:%02X:%02X",
                 m[0], m[1], m[2], m[3], m[4], m[5]);
    }
}

esp_err_t wifi_init_softap()
{
    esp_err_t err;

    // Init NVS (required by Wi-Fi)
    err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID,
        &wifi_event_handler, nullptr));

    wifi_config_t wifi_config = {};
    // SSID "ESP32-CAR", password "12345678"
    std::strcpy((char *)wifi_config.ap.ssid, "ESP32-CAR");
    wifi_config.ap.ssid_len = std::strlen("ESP32-CAR");
    std::strcpy((char *)wifi_config.ap.password, "12345678");
    wifi_config.ap.max_connection = 4;
    wifi_config.ap.authmode = WIFI_AUTH_WPA_WPA2_PSK;
    wifi_config.ap.channel = 1;
    wifi_config.ap.ssid_hidden = 0;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG_WIFI,
             "SoftAP initialized. SSID: ESP32-CAR, PASS: 12345678");
    return ESP_OK;
}
