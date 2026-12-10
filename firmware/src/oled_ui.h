#ifndef OLED_UI_H_
#define OLED_UI_H_

#include <stdbool.h>
#include <stdint.h>

#define OLED_UI_MIN_INTERVAL_US 50000u /* max 20 Hz */

void oled_ui_init(void);
void oled_ui_update(
    uint64_t now_us,
    uint32_t clk_sys_mhz,
    bool tone_active,
    uint8_t button_mask);

#endif
