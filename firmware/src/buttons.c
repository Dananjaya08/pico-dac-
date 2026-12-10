#include "buttons.h"

#include <stdio.h>

#include "hardware/gpio.h"
#include "pico/time.h"

typedef struct {
    uint gpio;
    const char *name;
    bool raw_pressed;
    bool stable_pressed;
    uint64_t last_raw_change_us;
} button_state_t;

static button_state_t buttons[BTN_COUNT] = {
    {.gpio = BUTTON_UP_GPIO, .name = "UP"},
    {.gpio = BUTTON_DOWN_GPIO, .name = "DOWN"},
    {.gpio = BUTTON_OK_GPIO, .name = "OK"},
    {.gpio = BUTTON_BACK_GPIO, .name = "BACK"},
};

static uint8_t stable_mask = 0;

void buttons_init(void)
{
    const uint64_t now_us = time_us_64();
    stable_mask = 0;

    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; ++i) {
        gpio_init(buttons[i].gpio);
        gpio_set_dir(buttons[i].gpio, GPIO_IN);
        gpio_pull_up(buttons[i].gpio);

        const bool pressed = !gpio_get(buttons[i].gpio);
        buttons[i].raw_pressed = pressed;
        buttons[i].stable_pressed = pressed;
        buttons[i].last_raw_change_us = now_us;
        if (pressed) {
            stable_mask |= (uint8_t)(1u << i);
        }
    }
}

void buttons_poll(uint64_t now_us)
{
    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; ++i) {
        const bool raw_pressed = !gpio_get(buttons[i].gpio);
        if (raw_pressed != buttons[i].raw_pressed) {
            buttons[i].raw_pressed = raw_pressed;
            buttons[i].last_raw_change_us = now_us;
        }

        if (buttons[i].stable_pressed != buttons[i].raw_pressed &&
            (now_us - buttons[i].last_raw_change_us) >= BUTTON_DEBOUNCE_US) {
            buttons[i].stable_pressed = buttons[i].raw_pressed;
            if (buttons[i].stable_pressed) {
                stable_mask |= (uint8_t)(1u << i);
            } else {
                stable_mask &= (uint8_t)~(1u << i);
            }
            printf("button=%s event=%s uptime_ms=%llu\r\n",
                   buttons[i].name,
                   buttons[i].stable_pressed ? "press" : "release",
                   (unsigned long long)(now_us / 1000u));
        }
    }
}

bool button_is_pressed(button_id_t id)
{
    if ((uint32_t)id >= (uint32_t)BTN_COUNT) {
        return false;
    }
    return buttons[id].stable_pressed;
}

uint8_t buttons_get_mask(void)
{
    return stable_mask;
}
