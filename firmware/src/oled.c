#include "oled.h"

#include <stdio.h>
#include <string.h>

#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "pico/time.h"

#define OLED_I2C_PORT i2c1
#define OLED_SCAN_START_ADDR 0x08u
#define OLED_SCAN_END_ADDR 0x77u
#define OLED_PROBE_TIMEOUT_US 2000u
#define OLED_CMD_TIMEOUT_US 5000u
#define OLED_DATA_TIMEOUT_US 15000u

static uint8_t framebuffer[OLED_WIDTH * OLED_PAGES];
static uint8_t page_packet[1u + OLED_WIDTH];
static uint8_t dirty_pages = 0;
static uint8_t next_flush_page = 0;
static bool oled_present = false;
static uint32_t flush_max_us = 0;

/* Minimal 5x7 ASCII font (0x20 .. 0x7E), ported as data from reference/esp32/oled_ui.c */
static const uint8_t font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* ' ' */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* '!' */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* '"' */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* '#' */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* '$' */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* '%' */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* '&' */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* ''' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* '(' */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* ')' */
    {0x14, 0x08, 0x3E, 0x08, 0x14}, /* '*' */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* '+' */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* ',' */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* '-' */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* '.' */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* '/' */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* '0' */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* '1' */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* '2' */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* '3' */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* '4' */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* '5' */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* '6' */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* '7' */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* '8' */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* '9' */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* ':' */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* ';' */
    {0x08, 0x14, 0x22, 0x41, 0x00}, /* '<' */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* '=' */
    {0x00, 0x41, 0x22, 0x14, 0x08}, /* '>' */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* '?' */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* '@' */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 'A' */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* 'B' */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* 'C' */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 'D' */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* 'E' */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* 'F' */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* 'G' */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 'H' */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* 'I' */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* 'J' */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* 'K' */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* 'L' */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* 'M' */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 'N' */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 'O' */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* 'P' */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 'Q' */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* 'R' */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* 'S' */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* 'T' */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 'U' */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 'V' */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* 'W' */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* 'X' */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* 'Y' */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* 'Z' */
    {0x00, 0x7F, 0x41, 0x41, 0x00}, /* '[' */
    {0x02, 0x04, 0x08, 0x10, 0x20}, /* '\' */
    {0x00, 0x41, 0x41, 0x7F, 0x00}, /* ']' */
    {0x04, 0x02, 0x01, 0x02, 0x04}, /* '^' */
    {0x40, 0x40, 0x40, 0x40, 0x40}, /* '_' */
    {0x00, 0x01, 0x02, 0x04, 0x00}, /* '`' */
    {0x20, 0x54, 0x54, 0x54, 0x78}, /* 'a' */
    {0x7F, 0x48, 0x44, 0x44, 0x38}, /* 'b' */
    {0x38, 0x44, 0x44, 0x44, 0x20}, /* 'c' */
    {0x38, 0x44, 0x44, 0x48, 0x7F}, /* 'd' */
    {0x38, 0x54, 0x54, 0x54, 0x18}, /* 'e' */
    {0x08, 0x7E, 0x09, 0x01, 0x02}, /* 'f' */
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, /* 'g' */
    {0x7F, 0x08, 0x04, 0x04, 0x78}, /* 'h' */
    {0x00, 0x44, 0x7D, 0x40, 0x00}, /* 'i' */
    {0x20, 0x40, 0x44, 0x3D, 0x00}, /* 'j' */
    {0x7F, 0x10, 0x28, 0x44, 0x00}, /* 'k' */
    {0x00, 0x41, 0x7F, 0x40, 0x00}, /* 'l' */
    {0x7C, 0x04, 0x18, 0x04, 0x78}, /* 'm' */
    {0x7C, 0x08, 0x04, 0x04, 0x78}, /* 'n' */
    {0x38, 0x44, 0x44, 0x44, 0x38}, /* 'o' */
    {0x7C, 0x14, 0x14, 0x14, 0x08}, /* 'p' */
    {0x08, 0x14, 0x14, 0x18, 0x7C}, /* 'q' */
    {0x7C, 0x08, 0x04, 0x04, 0x08}, /* 'r' */
    {0x48, 0x54, 0x54, 0x54, 0x20}, /* 's' */
    {0x04, 0x3F, 0x44, 0x40, 0x20}, /* 't' */
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, /* 'u' */
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, /* 'v' */
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, /* 'w' */
    {0x44, 0x28, 0x10, 0x28, 0x44}, /* 'x' */
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, /* 'y' */
    {0x44, 0x64, 0x54, 0x4C, 0x44}, /* 'z' */
    {0x00, 0x08, 0x36, 0x41, 0x00}, /* '{' */
    {0x00, 0x00, 0x7F, 0x00, 0x00}, /* '|' */
    {0x00, 0x41, 0x36, 0x08, 0x00}, /* '}' */
    {0x10, 0x08, 0x08, 0x10, 0x08}, /* '~' */
};

static bool oled_write_cmd(uint8_t cmd)
{
    const uint8_t buf[2] = {0x00u, cmd};
    const int written = i2c_write_timeout_us(
        OLED_I2C_PORT, OLED_I2C_ADDR, buf, sizeof(buf), false, OLED_CMD_TIMEOUT_US);
    return written == (int)sizeof(buf);
}

static bool oled_scan_bus_and_probe_oled(void)
{
    bool found_oled = false;
    uint32_t found_count = 0;

    printf("I2C1 scan (0x%02X-0x%02X, SDA=GP%u, SCL=GP%u):",
           OLED_SCAN_START_ADDR,
           OLED_SCAN_END_ADDR,
           OLED_I2C_SDA_GPIO,
           OLED_I2C_SCL_GPIO);

    for (uint8_t addr = OLED_SCAN_START_ADDR; addr <= OLED_SCAN_END_ADDR; ++addr) {
        uint8_t rx = 0;
        const int rc = i2c_read_timeout_us(
            OLED_I2C_PORT, addr, &rx, 1u, false, OLED_PROBE_TIMEOUT_US);
        if (rc >= 0) {
            printf(" 0x%02X", addr);
            ++found_count;
            if (addr == OLED_I2C_ADDR) {
                found_oled = true;
            }
        }
    }

    if (found_count == 0u) {
        printf(" none");
    }
    printf("\r\n");

    return found_oled;
}

bool oled_init(void)
{
    i2c_init(OLED_I2C_PORT, OLED_I2C_BAUD_HZ);
    gpio_set_function(OLED_I2C_SDA_GPIO, GPIO_FUNC_I2C);
    gpio_set_function(OLED_I2C_SCL_GPIO, GPIO_FUNC_I2C);
    gpio_pull_up(OLED_I2C_SDA_GPIO);
    gpio_pull_up(OLED_I2C_SCL_GPIO);

    oled_present = false;
    flush_max_us = 0;
    next_flush_page = 0;
    memset(framebuffer, 0, sizeof(framebuffer));
    dirty_pages = 0;

    if (!oled_scan_bus_and_probe_oled()) {
        printf("WARNING: OLED not found at 0x%02X (I2C1 SDA=GP%u SCL=GP%u); "
               "continuing without OLED\r\n",
               OLED_I2C_ADDR,
               OLED_I2C_SDA_GPIO,
               OLED_I2C_SCL_GPIO);
        return false;
    }

    static const uint8_t init_seq[] = {
        0xAEu,        /* Display OFF */
        0xD5u, 0x80u, /* Clock divide */
        0xA8u, 0x3Fu, /* Multiplex 1/64 */
        0xD3u, 0x00u, /* Display offset */
        0x40u,        /* Start line 0 */
        0x8Du, 0x14u, /* Charge pump ON */
        0x20u, 0x00u, /* Horizontal addressing mode */
        0xA1u,        /* Segment remap: tested orientation */
        0xC8u,        /* COM scan dec: tested orientation */
        0xDAu, 0x12u, /* COM pins */
        0x81u, 0xCFu, /* Contrast */
        0xD9u, 0xF1u, /* Precharge */
        0xDBu, 0x40u, /* VCOMH */
        0xA4u,        /* Resume RAM */
        0xA6u,        /* Normal display */
        0xAFu         /* Display ON */
    };

    for (size_t i = 0; i < sizeof(init_seq); ++i) {
        if (!oled_write_cmd(init_seq[i])) {
            printf("WARNING: OLED init failed at cmd[%u]=0x%02X (addr=0x%02X); "
                   "continuing without OLED\r\n",
                   (unsigned)i,
                   init_seq[i],
                   OLED_I2C_ADDR);
            return false;
        }
    }

    oled_present = true;
    dirty_pages = 0xFFu;
    printf("OLED SSD1306/SSD1315 initialized at 0x%02X\r\n", OLED_I2C_ADDR);
    return true;
}

bool oled_is_present(void)
{
    return oled_present;
}

void oled_clear(void)
{
    for (uint8_t page = 0; page < OLED_PAGES; ++page) {
        uint8_t *page_ptr = &framebuffer[page * OLED_WIDTH];
        for (uint16_t x = 0; x < OLED_WIDTH; ++x) {
            if (page_ptr[x] != 0u) {
                memset(page_ptr, 0, OLED_WIDTH);
                dirty_pages |= (uint8_t)(1u << page);
                break;
            }
        }
    }
}

void oled_set_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= (int)OLED_WIDTH || y < 0 || y >= (int)OLED_HEIGHT) {
        return;
    }

    const uint8_t page = (uint8_t)((uint32_t)y >> 3u);
    const uint16_t idx = (uint16_t)page * OLED_WIDTH + (uint16_t)x;
    const uint8_t bit = (uint8_t)(1u << ((uint32_t)y & 7u));
    const uint8_t old_val = framebuffer[idx];
    const uint8_t new_val = on ? (uint8_t)(old_val | bit) : (uint8_t)(old_val & (uint8_t)~bit);

    if (new_val != old_val) {
        framebuffer[idx] = new_val;
        dirty_pages |= (uint8_t)(1u << page);
    }
}

void oled_draw_char(int x, int y, char c, uint8_t scale, bool inv)
{
    if (scale == 0u) {
        return;
    }
    if (c < 0x20 || c > 0x7E) {
        c = '?';
    }

    const uint8_t *glyph = font5x7[(uint8_t)(c - 0x20)];
    for (int col = 0; col < 6; ++col) {
        const uint8_t bits = (col < 5) ? glyph[col] : 0u;
        for (int row = 0; row < 8; ++row) {
            bool on = (bits & (1u << row)) != 0u;
            if (inv) {
                on = !on;
            }
            if (scale == 1u) {
                oled_set_pixel(x + col, y + row, on);
            } else {
                for (uint8_t dx = 0; dx < scale; ++dx) {
                    for (uint8_t dy = 0; dy < scale; ++dy) {
                        oled_set_pixel(
                            x + col * (int)scale + (int)dx,
                            y + row * (int)scale + (int)dy,
                            on);
                    }
                }
            }
        }
    }
}

void oled_draw_text(int x, int y, const char *text, uint8_t scale, bool inv)
{
    if (!text || scale == 0u) {
        return;
    }
    while (*text != '\0') {
        oled_draw_char(x, y, *text++, scale, inv);
        x += 6 * (int)scale;
    }
}

void oled_draw_rect(int x, int y, int w, int h, bool on)
{
    if (w <= 0 || h <= 0) {
        return;
    }

    for (int ix = 0; ix < w; ++ix) {
        oled_set_pixel(x + ix, y, on);
        oled_set_pixel(x + ix, y + h - 1, on);
    }
    for (int iy = 0; iy < h; ++iy) {
        oled_set_pixel(x, y + iy, on);
        oled_set_pixel(x + w - 1, y + iy, on);
    }
}

void oled_fill_rect(int x, int y, int w, int h, bool on)
{
    if (w <= 0 || h <= 0) {
        return;
    }

    for (int iy = 0; iy < h; ++iy) {
        for (int ix = 0; ix < w; ++ix) {
            oled_set_pixel(x + ix, y + iy, on);
        }
    }
}

void oled_flush_step(void)
{
    if (!oled_present || dirty_pages == 0u) {
        return;
    }

    uint8_t page = next_flush_page;
    uint8_t offset = 0;
    for (; offset < OLED_PAGES; ++offset) {
        const uint8_t candidate = (uint8_t)((next_flush_page + offset) % OLED_PAGES);
        if ((dirty_pages & (uint8_t)(1u << candidate)) != 0u) {
            page = candidate;
            break;
        }
    }
    if (offset == OLED_PAGES) {
        return;
    }

    const uint64_t start_us = time_us_64();

    const uint8_t addr_cmds[7] = {
        0x00u,
        0x21u,
        0x00u,
        (uint8_t)(OLED_WIDTH - 1u),
        0x22u,
        page,
        page,
    };
    const int cmd_rc = i2c_write_timeout_us(
        OLED_I2C_PORT,
        OLED_I2C_ADDR,
        addr_cmds,
        sizeof(addr_cmds),
        false,
        OLED_CMD_TIMEOUT_US);

    if (cmd_rc == (int)sizeof(addr_cmds)) {
        page_packet[0] = 0x40u;
        memcpy(&page_packet[1], &framebuffer[page * OLED_WIDTH], OLED_WIDTH);
        const int data_rc = i2c_write_timeout_us(
            OLED_I2C_PORT,
            OLED_I2C_ADDR,
            page_packet,
            sizeof(page_packet),
            false,
            OLED_DATA_TIMEOUT_US);
        if (data_rc == (int)sizeof(page_packet)) {
            dirty_pages &= (uint8_t)~(1u << page);
        } else {
            oled_present = false;
            dirty_pages = 0u;
            printf("WARNING: OLED data write failed (rc=%d); disabling OLED flush\r\n", data_rc);
        }
    } else {
        oled_present = false;
        dirty_pages = 0u;
        printf("WARNING: OLED cmd write failed (rc=%d); disabling OLED flush\r\n", cmd_rc);
    }

    next_flush_page = (uint8_t)((page + 1u) % OLED_PAGES);

    const uint32_t elapsed_us = (uint32_t)(time_us_64() - start_us);
    if (elapsed_us > flush_max_us) {
        flush_max_us = elapsed_us;
    }
}

uint32_t oled_get_flush_max_us(void)
{
    return flush_max_us;
}
