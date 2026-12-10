#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"
#include "tusb.h"
#include "usb_device.h"
#include "buttons.h"
#include "i2s_tone.h"
#include "i2s_tone_config.h"
#include "oled.h"
#include "oled_ui.h"

#define INDICATOR_GPIO 15u

int main(void)
{
    stdio_init_all();

    gpio_init(INDICATOR_GPIO);
    gpio_set_dir(INDICATOR_GPIO, GPIO_OUT);

    const tusb_rhport_init_t device_init = {
        .role = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_AUTO,
    };

    if (!tusb_init(0, &device_init)) {
        printf("USB initialization failed\r\n");
        while (true) {
            tight_loop_contents();
        }
    }

    const bool i2s_started = i2s_tone_init();
    if (i2s_started) {
        printf("Pico DAC USB and I2S tone initialized\r\n");
    } else {
        printf(
            "I2S initialization failed: clk_sys=%" PRIu32
            " Hz expected=%u Hz\r\n",
            clock_get_hz(clk_sys),
            I2S_TONE_SYS_CLOCK_HZ);
    }

    (void)oled_init();
    oled_ui_init();
    buttons_init();

    uint32_t iteration = 0;
    uint32_t previous_dma_blocks = 0;
    bool indicator_state = false;
    bool last_tone_active = false;
    uint64_t next_report_us = time_us_64() + 1000000;

    while (true) {
        tud_task();
        usb_audio_discard_task();
        if (i2s_started) {
            i2s_tone_poll();
        }

        const uint64_t now_us = time_us_64();
        buttons_poll(now_us);
        oled_ui_update(
            now_us,
            clock_get_hz(clk_sys) / 1000000u,
            i2s_started && last_tone_active,
            buttons_get_mask());
        oled_flush_step();

        if (now_us >= next_report_us) {
            ++iteration;

            printf("iteration=%" PRIu32
                   " clk_sys=%" PRIu32 " Hz"
                   " clk_usb=%" PRIu32 " Hz"
                   " clk_peri=%" PRIu32 " Hz"
                   " uptime_ms=%llu"
                   " oled_flush_max_us=%" PRIu32 "\r\n",
                   iteration,
                   clock_get_hz(clk_sys),
                   clock_get_hz(clk_usb),
                   clock_get_hz(clk_peri),
                   (unsigned long long)(now_us / 1000),
                   oled_get_flush_max_us());

            if (i2s_started) {
                const i2s_tone_stats_t stats = i2s_tone_take_stats();
                const uint32_t blocks_per_second =
                    stats.dma_blocks - previous_dma_blocks;
                previous_dma_blocks = stats.dma_blocks;
                last_tone_active = stats.tone_active;
                printf(
                    "i2s_rate=%u Hz dma_blocks=%" PRIu32
                    "/s max_irq_us=%" PRIu32 " txstall=%" PRIu32
                    " fifo_words=%u tone_active=%u\r\n",
                    I2S_TONE_SAMPLE_RATE_HZ,
                    blocks_per_second,
                    stats.max_irq_duration_us,
                    stats.txstall_events,
                    stats.tx_fifo_level,
                    stats.tone_active ? 1u : 0u);
            }

            indicator_state = !indicator_state;
            gpio_put(INDICATOR_GPIO, indicator_state);
            next_report_us += 1000000;
        }

        tight_loop_contents();
    }
}
