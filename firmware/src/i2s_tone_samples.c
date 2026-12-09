#include <stdint.h>

#include "i2s_tone_config.h"
#include "i2s_tone_samples.h"

static const int32_t left_1khz_pcm24[48] = {
    0, 34625, 68657, 101515, 132636, 161487, 187575, 210454,
    229731, 245078, 256232, 263002, 265271, 263002, 256232, 245078,
    229731, 210454, 187575, 161487, 132636, 101515, 68657, 34625,
    0, -34625, -68657, -101515, -132636, -161487, -187575, -210454,
    -229731, -245078, -256232, -263002, -265271, -263002, -256232,
    -245078, -229731, -210454, -187575, -161487, -132636, -101515,
    -68657, -34625,
};

static const int32_t right_2khz_pcm24[24] = {
    0, 68657, 132636, 187575, 229731, 256232, 265271, 256232,
    229731, 187575, 132636, 68657, 0, -68657, -132636, -187575,
    -229731, -256232, -265271, -256232, -229731, -187575, -132636,
    -68657,
};

void i2s_tone_fill_dma_buffer(uint32_t *buffer)
{
    for (uint32_t frame = 0; frame < I2S_TONE_FRAMES_PER_DMA_BUFFER; ++frame) {
        const int32_t left = left_1khz_pcm24[frame];
        const int32_t right = right_2khz_pcm24[frame % 24u];
        /* Program PIO ini mengeluarkan kata FIFO pertama dengan LRCLK=1
         * (kanan). Jadi kata pertama adalah KANAN dan kata kedua KIRI. */
        buffer[frame * I2S_TONE_WORDS_PER_FRAME] = (uint32_t)right << 8;
        buffer[frame * I2S_TONE_WORDS_PER_FRAME + 1u] = (uint32_t)left << 8;
    }
}
