#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_hosted_ota.h"

#define C6_TX (26) // Check your Waveshare schematic for P4->C6 UART pins
#define C6_RX (27)
#define C6_RST (54)

void app_main(void) {
    // 1. Setup UART0 (USB)
    uart_config_t uart0_cfg = {.baud_rate = 115200, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE};
    uart_param_config(UART_NUM_0, &uart0_cfg);
    uart_driver_install(UART_NUM_0, 1024, 1024, 0, NULL, 0);

    // 2. Setup UART1 (Connected to C6)
    uart_config_t uart1_cfg = {.baud_rate = 115200, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE};
    uart_param_config(UART_NUM_1, &uart1_cfg);
    uart_set_pin(UART_NUM_1, C6_TX, C6_RX, -1, -1);
    uart_driver_install(UART_NUM_1, 1024, 1024, 0, NULL, 0);

    // 3. Put C6 into Boot Mode (You might need to manual jumper GPIO9 to GND here)
    gpio_set_direction(C6_RST, GPIO_MODE_OUTPUT);
    gpio_set_level(C6_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(C6_RST, 1);

    uint8_t data[1024];
    while (1) {
        // Pipe USB -> C6
        int len = uart_read_bytes(UART_NUM_0, data, sizeof(data), 1);
        if (len > 0) uart_write_bytes(UART_NUM_1, (const char*)data, len);

        // Pipe C6 -> USB
        len = uart_read_bytes(UART_NUM_1, data, sizeof(data), 1);
        if (len > 0) uart_write_bytes(UART_NUM_0, (const char*)data, len);
    }
}
