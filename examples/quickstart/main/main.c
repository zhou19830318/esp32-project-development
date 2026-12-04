#include <inttypes.h>

#include "esp_chip_info.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_idf_version.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "quickstart";

static void log_device_info(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    ESP_LOGI(TAG, "ESP-IDF version: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "chip model=%d revision=%d cores=%d features=0x%" PRIx32,
             chip_info.model,
             chip_info.revision,
             chip_info.cores,
             chip_info.features);
    ESP_LOGI(TAG, "free heap=%zu bytes, minimum free heap=%zu bytes",
             esp_get_free_heap_size(),
             esp_get_minimum_free_heap_size());
    ESP_LOGI(TAG, "reset reason=%d", esp_reset_reason());
}

void app_main(void)
{
    log_device_info();
    ESP_LOGI(TAG, "ESP32 quickstart is running");

    uint32_t heartbeat = 0;
    while (true) {
        ESP_LOGI(TAG,
                 "heartbeat=%" PRIu32 ", free heap=%zu bytes, minimum free heap=%zu bytes",
                 heartbeat++,
                 esp_get_free_heap_size(),
                 esp_get_minimum_free_heap_size());
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
