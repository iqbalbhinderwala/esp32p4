#include <stdio.h>
#include "esp_heap_caps.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "bsp/touch.h"
#include "esp_lcd_panel_ops.h"
#include "lvgl.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_log.h"

static const char *TAG = "VERIFY";

extern void wifi_main(void);

#define TOUCH_RST_PIN  GPIO_NUM_7
#define TOUCH_INT_PIN  GPIO_NUM_8
#define LCD_H_RES 800
#define LCD_V_RES 1280
lv_obj_t *label;
static void lvgl_tick_callback(void *arg)
{
    lv_tick_inc((uint32_t)1);
}
static void lvgl_touch_read(lv_indev_t * indev, lv_indev_data_t * data)
{
    esp_lcd_touch_handle_t touch = (esp_lcd_touch_handle_t)lv_indev_get_user_data(indev);

    esp_lcd_touch_point_data_t points[5];
    uint8_t count = 0;

    // Read raw data from the controller
    esp_lcd_touch_read_data(touch);

    // Get parsed touch points
    esp_lcd_touch_get_data(touch, points, &count, 5);

    if (count > 0) {
        data->point.x = points[0].x;
        data->point.y = points[0].y;
        data->state = LV_INDEV_STATE_PRESSED;
        lv_label_set_text_fmt(label, "Pressed at\nX: %d\nY: %d", (int)data->point.x, (int)data->point.y);
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
         lv_label_set_text_fmt(label, "WIFI connected to IP: " IPSTR, IP2STR(&event->ip_info.ip));
    }
}

void app_main(void)
{
    esp_log_level_set("*", ESP_LOG_INFO);

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << TOUCH_RST_PIN) | (1ULL << TOUCH_INT_PIN),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&io_conf);
    gpio_set_level(TOUCH_RST_PIN, 0);
    gpio_set_level(TOUCH_INT_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(20)); // Hold reset
    gpio_set_level(TOUCH_RST_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(200)); // CRITICAL: Wait for GT9271 to boot

    lv_display_t *disp = bsp_display_start();
    lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_270); 
    
    i2c_master_bus_handle_t i2c_bus = bsp_i2c_get_handle(); 
    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &lvgl_tick_callback,
        .arg = NULL,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t lvgl_tick_timer;
    esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer);
    esp_timer_start_periodic(lvgl_tick_timer, 5000); // 5ms is recommended for ESP32-P4

    esp_lcd_touch_handle_t touch_handle = NULL;
    bsp_touch_new(NULL, &touch_handle);
    vTaskDelay(pdMS_TO_TICKS(1000)); 
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, lvgl_touch_read);
    lv_indev_set_user_data(indev, (void*)touch_handle);
    lv_indev_set_display(indev, disp);
    
    bsp_display_backlight_on();

    label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "ESP32-P4 Brookesia Ready");
    lv_obj_center(label);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // 2. Initialize Wi-Fi (This triggers the SDIO handshake)
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // 3. Set mode and start (This tells the C6 to turn on its radio)
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = "abc",
            .password = "abc",
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();

    // 2. Register the handler for IP events
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, 
                                        &event_handler, sta_netif, &instance_any_id);

    ESP_ERROR_CHECK(esp_wifi_connect());

    while (1) {
        uint32_t delay_ms = lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

