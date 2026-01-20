
#include <stdio.h>
#include "esp_log.h"            // Fixes ESP_LOGI
#include "esp_system.h"         // Fixes esp_restart
#include "bsp/esp32_p4_nano.h"  // Fixes bsp_ functions (Check your BSP folder for exact name)
#include "esp_hosted_ota.h"
#include "driver/sdmmc_host.h"  // Fixes SDIO host functions

static const char *TAG = "OTA";

// The CMake command above creates these symbols
extern const uint8_t network_adapter_bin_start[] asm("_binary_network_adapter_bin_start");
extern const uint8_t network_adapter_bin_end[]   asm("_binary_network_adapter_bin_end");

void app_main(void) {

    extern const uint8_t network_adapter_bin_start[] asm("_binary_network_adapter_bin_start");
    extern const uint8_t network_adapter_bin_end[]   asm("_binary_network_adapter_bin_end");
    size_t bin_size = (size_t)(network_adapter_bin_end - network_adapter_bin_start);

    ESP_LOGI("OTA", "Resetting C6...");
    gpio_set_direction(54, GPIO_MODE_OUTPUT);
    gpio_set_level(54, 0); // Pulse C6_EN Low
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(54, 1); // Release C6_EN
    vTaskDelay(pdMS_TO_TICKS(500)); // Wait for C6 bootloader to listen


    ESP_LOGI(TAG, "Starting C6 OTA (%zu bytes)...", bin_size);

    // 1. Begin the OTA process
    esp_err_t err = esp_hosted_slave_ota_begin();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "OTA Begin failed: %s", esp_err_to_name(err));
        return;
    }

    // 2. Write the binary data (The C6 handles the chunking internally)
    err = esp_hosted_slave_ota_write(network_adapter_bin_start, bin_size);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "OTA Write failed: %s", esp_err_to_name(err));
        return;
    }

    // 3. End and Reboot the C6
    err = esp_hosted_slave_ota_end();
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "C6 Update Success! Restarting P4 in 2s...");
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
    } else {
        ESP_LOGE(TAG, "OTA End failed: %s", esp_err_to_name(err));
    }
}
