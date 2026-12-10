#ifndef OLED_H_
#define OLED_H_

#include <stdbool.h>
#include <stdint.h>

#define OLED_WIDTH 128u
#define OLED_HEIGHT 64u
#define OLED_PAGES (OLED_HEIGHT / 8u)
#define OLED_I2C_ADDR 0x3Cu
#define OLED_I2C_SDA_GPIO 6u
#define OLED_I2C_SCL_GPIO 7u
#define OLED_I2C_BAUD_HZ 400000u

bool oled_init(void);
bool oled_is_present(void);
void oled_clear(void);
void oled_set_pixel(int x, int y, bool on);
void oled_draw_char(int x, int y, char c, uint8_t scale, bool inv);
void oled_draw_text(int x, int y, const char *text, uint8_t scale, bool inv);
void oled_draw_rect(int x, int y, int w, int h, bool on);
void oled_fill_rect(int x, int y, int w, int h, bool on);
void oled_flush_step(void);
uint32_t oled_get_flush_max_us(void);

#endif
