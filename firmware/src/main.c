#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "hardware/clocks.h"
#include "pico/stdlib.h"

#define INDICATOR_GPIO 15u

int main(void)
{
    stdio_init_all();

    gpio_init(INDICATOR_GPIO);
    gpio_set_dir(INDICATOR_GPIO, GPIO_OUT);

    uint32_t iteration = 0;
    bool indicator_state = false;

    while (true) {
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
               (unsigned long long)(time_us_64() / 1000));

        indicator_state = !indicator_state;
        gpio_put(INDICATOR_GPIO, indicator_state);

        sleep_ms(1000);
    }
}
