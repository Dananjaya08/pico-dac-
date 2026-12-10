#ifndef BUTTONS_H_
#define BUTTONS_H_

#include <stdbool.h>
#include <stdint.h>

#define BUTTON_UP_GPIO 10u
#define BUTTON_DOWN_GPIO 11u
#define BUTTON_OK_GPIO 12u
#define BUTTON_BACK_GPIO 13u
#define BUTTON_DEBOUNCE_US 20000u

typedef enum {
    BTN_UP = 0,
    BTN_DOWN,
    BTN_OK,
    BTN_BACK,
    BTN_COUNT
} button_id_t;

void buttons_init(void);
void buttons_poll(uint64_t now_us);
bool button_is_pressed(button_id_t id);
uint8_t buttons_get_mask(void);

#endif
