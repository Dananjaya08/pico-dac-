#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"
#include "tusb.h"
#include "usb_device.h"
#include "i2s_tone_config.h"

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

    printf("Pico DAC USB device initialized\r\n");

    uint32_t iteration = 0;
    bool indicator_state = false;
    uint64_t next_report_us = time_us_64() + 1000000;

    while (true) {
        tud_task();
        usb_audio_discard_task();

        const uint64_t now_us = time_us_64();
        if (now_us >= next_report_us) {
            ++iteration;

            printf("iteration=%" PRIu32
                   " clk_sys=%" PRIu32 " Hz"
                   " clk_usb=%" PRIu32 " Hz"
                   " clk_peri=%" PRIu32 " Hz"
                   " uptime_ms=%llu\r\n",
                   iteration,
                   clock_get_hz(clk_sys),
                   clock_get_hz(clk_usb),
                   clock_get_hz(clk_peri),
                   (unsigned long long)(now_us / 1000));

            indicator_state = !indicator_state;
            gpio_put(INDICATOR_GPIO, indicator_state);
            next_report_us += 1000000;
        }

        tight_loop_contents();
    }
}
