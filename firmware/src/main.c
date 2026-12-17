#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"
#include "tusb.h"
#include "usb_device.h"
#include "buttons.h"
#include "i2s_audio.h"
#include "i2s_tone.h"
#include "i2s_tone_config.h"
#include "oled.h"
#include "oled_ui.h"

#ifndef FW_GIT_SHA
#define FW_GIT_SHA "unknown"
#endif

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
        printf("Pico DAC USB and I2S tone initialized fw=%s\r\n", FW_GIT_SHA);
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
    uint64_t previous_usb_rx_bytes = 0;
    uint32_t last_logged_applied_rate_hz = 0;
    bool indicator_state = false;
    bool last_tone_active = false;
    uint64_t next_report_us = time_us_64() + 1000000;

    while (true) {
        tud_task();
        if (i2s_started) {
            i2s_tone_poll();
            const uint32_t applied_rate_hz = i2s_tone_sample_rate_hz();
            if (applied_rate_hz != last_logged_applied_rate_hz) {
                printf(
                    "I2S rate applied=%" PRIu32 " Hz\r\n",
                    applied_rate_hz);
                last_logged_applied_rate_hz = applied_rate_hz;
            }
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
                   " fw=%s"
                   " clk_sys=%" PRIu32 " Hz"
                   " clk_usb=%" PRIu32 " Hz"
                   " clk_peri=%" PRIu32 " Hz"
                   " uptime_ms=%llu"
                   " oled_flush_max_us=%" PRIu32 "\r\n",
                   iteration,
                   FW_GIT_SHA,
                   clock_get_hz(clk_sys),
                   clock_get_hz(clk_usb),
                   clock_get_hz(clk_peri),
                   (unsigned long long)(now_us / 1000),
                   oled_get_flush_max_us());

            const usb_audio_stats_t usb_stats = usb_audio_take_stats();
            const uint64_t usb_rx_bytes_per_second =
                usb_stats.rx_bytes_total - previous_usb_rx_bytes;
            previous_usb_rx_bytes = usb_stats.rx_bytes_total;
            printf(
                "usb_rx_bytes/s=%llu"
                " usb_frames_total=%llu"
                " usb_unexpected_pkt_sizes=%" PRIu32
                " overruns=%" PRIu32
                " feedback_ppm=%" PRId32
                " usb_gap_max_us=%" PRIu32
                " usb_gaps_over_2ms=%" PRIu32
                " usb_last_unexpected_size=%u"
                " usb_unexpected_by_size=<48:%" PRIu32
                ",48:%" PRIu32
                ",49-287:%" PRIu32
                ",288:%" PRIu32
                ",>288:%" PRIu32 ">\r\n",
                (unsigned long long)usb_rx_bytes_per_second,
                (unsigned long long)usb_stats.frames_total,
                usb_stats.unexpected_pkt_sizes,
                usb_stats.overruns,
                usb_stats.feedback_ppm,
                usb_stats.gap_max_us,
                usb_stats.gaps_over_2ms,
                (unsigned)usb_stats.last_unexpected_size,
                usb_stats.unexpected_by_size[0],
                usb_stats.unexpected_by_size[1],
                usb_stats.unexpected_by_size[2],
                usb_stats.unexpected_by_size[3],
                usb_stats.unexpected_by_size[4]);

            if (i2s_started) {
                const i2s_tone_stats_t stats = i2s_tone_take_stats();
                const uint32_t blocks_per_second =
                    stats.dma_blocks - previous_dma_blocks;
                previous_dma_blocks = stats.dma_blocks;
                last_tone_active = stats.tone_active;
                printf(
                    "i2s_rate=%" PRIu32 " Hz"
                    " rate_hz=%" PRIu32
                    " i2s_div_q8=%" PRIu32
                    " dither_high_blocks=%" PRIu32
                    " dma_blocks=%" PRIu32
                    "/s max_irq_us=%" PRIu32 " txstall=%" PRIu32
                    " fifo_words=%u tone_active=%u"
                    " ring_fill_min=%" PRIu32
                    " ring_fill_max=%" PRIu32
                    " underruns=%" PRIu32
                    " atten_db=%d state=%s\r\n",
                    stats.rate_hz,
                    stats.rate_hz,
                    stats.i2s_div_q8,
                    stats.dither_high_blocks,
                    blocks_per_second,
                    stats.max_irq_duration_us,
                    stats.txstall_events,
                    stats.tx_fifo_level,
                    stats.tone_active ? 1u : 0u,
                    stats.ring_fill_min,
                    stats.ring_fill_max,
                    stats.underruns,
                    OUTPUT_ATTEN_DB,
                    stats.state == I2S_TONE_STATE_RUN ? "RUN" : "PREFILL");
            }

            indicator_state = !indicator_state;
            gpio_put(INDICATOR_GPIO, indicator_state);
            next_report_us += 1000000;
        }

        tight_loop_contents();
    }
}
