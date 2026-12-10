#include "oled_ui.h"

#include <inttypes.h>
#include <stdio.h>

#include "buttons.h"
#include "oled.h"

static bool has_rendered = false;
static uint32_t last_clk_sys_mhz = 0;
static bool last_tone_active = false;
static uint8_t last_button_mask = 0;
static uint64_t last_render_us = 0;

static void oled_ui_render(
    uint32_t clk_sys_mhz,
    bool tone_active,
    uint8_t button_mask)
{
    static const char *const labels[BTN_COUNT] = {"UP", "DN", "OK", "BK"};
    static const int box_x[BTN_COUNT] = {2, 34, 66, 98};
    char line[24];

    oled_clear();

    oled_draw_text(40, 2, "PICO DAC", 1u, false);
    oled_fill_rect(0, 12, (int)OLED_WIDTH, 1, true);

    snprintf(line, sizeof(line), "clk_sys: %" PRIu32 " MHz", clk_sys_mhz);
    oled_draw_text(0, 17, line, 1u, false);

    snprintf(line, sizeof(line), "I2S tone: %s", tone_active ? "AKTIF" : "TIDAK");
    oled_draw_text(0, 29, line, 1u, false);

    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; ++i) {
        const bool pressed = (button_mask & (uint8_t)(1u << i)) != 0u;
        if (pressed) {
            oled_fill_rect(box_x[i], 44, 28, 18, true);
        } else {
            oled_draw_rect(box_x[i], 44, 28, 18, true);
        }
        oled_draw_text(box_x[i] + 8, 49, labels[i], 1u, pressed);
    }
}

void oled_ui_init(void)
{
    has_rendered = false;
    last_clk_sys_mhz = 0;
    last_tone_active = false;
    last_button_mask = 0;
    last_render_us = 0;
}

void oled_ui_update(
    uint64_t now_us,
    uint32_t clk_sys_mhz,
    bool tone_active,
    uint8_t button_mask)
{
    if (!oled_is_present()) {
        return;
    }

    const bool changed =
        !has_rendered ||
        clk_sys_mhz != last_clk_sys_mhz ||
        tone_active != last_tone_active ||
        button_mask != last_button_mask;

    if (!changed) {
        return;
    }

    if (has_rendered && (now_us - last_render_us) < OLED_UI_MIN_INTERVAL_US) {
        return;
    }

    oled_ui_render(clk_sys_mhz, tone_active, button_mask);
    has_rendered = true;
    last_render_us = now_us;
    last_clk_sys_mhz = clk_sys_mhz;
    last_tone_active = tone_active;
    last_button_mask = button_mask;
}
