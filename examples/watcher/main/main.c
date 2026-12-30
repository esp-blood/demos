#include <inttypes.h>

#include "bsp_display.h"
#include "bsp_io_expander.h"
#include "bsp_knob.h"
#include "bsp_pins.h"
#include "control.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "watcher";

int32_t esp_blood_set_brightness(int32_t percent)
{
    return bsp_display_set_brightness(percent);
}

static void draw_bars(esp_lcd_panel_handle_t panel)
{
    // CodeCraft e9305c7, bsp_display.c and bsp_display.h specify 16-bit
    // pixels and panel dimensions. Keep the row alive for queued DMA reads.
    static DMA_ATTR uint16_t row[BSP_LCD_H_RES];
    for (int x = 0; x < BSP_LCD_H_RES; ++x) {
        const int band = 7 * x / BSP_LCD_H_RES;
        row[x] = (band % 2) ? UINT16_MAX : 0;
    }
    for (int y = 0; y < BSP_LCD_V_RES; ++y) {
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, y, BSP_LCD_H_RES, y + 1, row));
    }
}

static void update(watcher_state_t *state, int counts, bool pressed)
{
    const watcher_result_t result = watcher_sample(state, counts, pressed);
    if (result == WATCHER_APPLIED) {
        ESP_LOGI(TAG, "counts=%d pressed=%d brightness=%" PRId32 "%%", counts, pressed, state->percent);
    } else if (result == WATCHER_FAILED) {
        ESP_LOGE(TAG, "write failed, last success=%" PRId32 "%%", state->percent);
    }
}

void app_main(void)
{
    // CodeCraft e9305c7, bsp_display.h and bsp_knob.h require one task
    // to serialize these operations. A successful display init sets 100%.
    esp_lcd_panel_handle_t panel;
    ESP_ERROR_CHECK(bsp_display_init(&panel, NULL));
    ESP_ERROR_CHECK(bsp_knob_init());
    draw_bars(panel);

    watcher_state_t state = {.percent = 100};
    if (watcher_apply(&state, 0, true) == WATCHER_FAILED) {
        ESP_LOGE(TAG, "initial write failed, last success=%" PRId32 "%%", state.percent);
    } else {
        ESP_LOGI(TAG, "boot brightness=%" PRId32 "%%", state.percent);
    }
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(40));
        // CodeCraft e9305c7, bsp_pins.h specifies an active-low button.
        // Read the level directly so an I2C error cannot simulate a release.
        int level;
        int counts;
        if (bsp_io_expander_get_level(BSP_EXP_PIN_KNOB_BTN, &level) != ESP_OK ||
            bsp_knob_get_delta(&counts) != ESP_OK) {
            ESP_LOGW(TAG, "skipped unreadable input");
            continue;
        }
        update(&state, counts, level == 0);
    }
}
