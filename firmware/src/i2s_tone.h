#ifndef I2S_TONE_H_
#define I2S_TONE_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t dma_blocks;
    uint32_t max_irq_duration_us;
    uint32_t txstall_events;
    uint32_t virtual_underruns;
    uint32_t ring_fill_min;
    uint32_t ring_fill_max;
    uint8_t tx_fifo_level;
    bool tone_active;
} i2s_tone_stats_t;

bool i2s_tone_init(void);
void i2s_tone_poll(void);
i2s_tone_stats_t i2s_tone_take_stats(void);

#endif
