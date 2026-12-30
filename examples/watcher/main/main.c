#include <inttypes.h>
#include <stdbool.h>

#include "bsp_display.h"
#include "bsp_io_expander.h"
#include "bsp_knob.h"
#include "bsp_pins.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "port.h"

#ifdef WATCHER_BASELINE
#include "policy.h"
#else
#include "watcher.h"
#endif

static const char *TAG = "watcher";

// CodeCraft e9305c7, bsp_display.h and bsp_knob.h require serialized task
// access. Only app_main's task uses this borrowed panel and encoder sample.
static esp_lcd_panel_handle_t panel;
static int delta;

// CodeCraft e9305c7, bsp_display.c and bsp_display.h define 16-bit pixels
// and panel dimensions. Queued DMA reads share the same immutable row.
static DMA_ATTR uint16_t row[BSP_LCD_H_RES];
static bool submitted;

int32_t watcher_display_init(void)
{
    return bsp_display_init(&panel, NULL);
}

int32_t watcher_knob_init(void)
{
    return bsp_knob_init();
}

int32_t watcher_width(void)
{
    return BSP_LCD_H_RES;
}

int32_t watcher_height(void)
{
    return BSP_LCD_V_RES;
}

int32_t watcher_pixel(int32_t x, int32_t color)
{
    if (!panel || submitted) {
        return ESP_ERR_INVALID_STATE;
    }
    if (x < 0 || x >= BSP_LCD_H_RES || color < 0 || color > UINT16_MAX) {
        return ESP_ERR_INVALID_ARG;
    }
    row[x] = (uint16_t)color;
    return ESP_OK;
}

int32_t watcher_draw(int32_t y)
{
    if (!panel) {
        return ESP_ERR_INVALID_STATE;
    }
    if (y < 0 || y >= BSP_LCD_V_RES) {
        return ESP_ERR_INVALID_ARG;
    }
    submitted = true;
    return esp_lcd_panel_draw_bitmap(panel, 0, y, BSP_LCD_H_RES, y + 1, row);
}

int32_t esp_blood_set_brightness(int32_t percent)
{
    return bsp_display_set_brightness(percent);
}

int32_t watcher_wait(int32_t ms)
{
    if (ms <= 0) {
        return ESP_ERR_INVALID_ARG;
    }
    vTaskDelay(pdMS_TO_TICKS(ms));
    return ESP_OK;
}

int32_t watcher_read(void)
{
    // CodeCraft e9305c7, bsp_pins.h specifies an active-low button.
    // Read the level directly so an I2C error cannot simulate a release.
    int level;
    if (bsp_io_expander_get_level(BSP_EXP_PIN_KNOB_BTN, &level) != ESP_OK ||
        bsp_knob_get_delta(&delta) != ESP_OK) {
        return -1;
    }
    return level == 0;
}

int32_t watcher_counts(void)
{
    return delta;
}

int32_t watcher_report(int32_t event, int32_t counts, int32_t pressed, int32_t percent)
{
    switch (event) {
    case 0:
        ESP_LOGI(TAG, "boot brightness=%" PRId32 "%%", percent);
        break;
    case 1:
        ESP_LOGI(TAG, "counts=%" PRId32 " pressed=%" PRId32 " brightness=%" PRId32 "%%",
                 counts, pressed, percent);
        break;
    case 2:
        ESP_LOGE(TAG, "write failed, last success=%" PRId32 "%%", percent);
        break;
    case 3:
        ESP_LOGW(TAG, "skipped unreadable input");
        break;
    }
    return ESP_OK;
}

void app_main(void)
{
    ESP_ERROR_CHECK(watcher_run() < 0 ? ESP_FAIL : ESP_OK);
}
