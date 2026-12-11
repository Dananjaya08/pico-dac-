#ifndef I2S_TONE_H_
#define I2S_TONE_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    I2S_TONE_STATE_PREFILL,
    I2S_TONE_STATE_RUN,
} i2s_tone_state_t;

typedef struct {
    uint32_t dma_blocks;
    uint32_t max_irq_duration_us;
    uint32_t txstall_events;
    uint32_t underruns;
    uint32_t ring_fill_min;
    uint32_t ring_fill_max;
    uint8_t tx_fifo_level;
    bool tone_active;
    i2s_tone_state_t state;
} i2s_tone_stats_t;

bool i2s_tone_init(void);
void i2s_tone_poll(void);
i2s_tone_stats_t i2s_tone_take_stats(void);

#endif
