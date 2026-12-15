#include "audio_ring.h"

#include "hardware/sync.h"

#define AUDIO_RING_MASK (AUDIO_RING_CAPACITY - 1u)

_Static_assert(
    (AUDIO_RING_CAPACITY & AUDIO_RING_MASK) == 0,
    "audio ring capacity must be a power of two");

static audio_frame_t ring_frames[AUDIO_RING_CAPACITY];
static volatile uint32_t wr_idx;
static volatile uint32_t rd_idx;
static volatile uint32_t flush_request;

bool audio_ring_push_from_usb_isr(audio_frame_t frame)
{
    const uint32_t write_index = wr_idx;
    const uint32_t read_index = rd_idx;
    __dmb();

    if ((uint32_t)(write_index - read_index) >= AUDIO_RING_CAPACITY) {
        return false;
    }

    ring_frames[write_index & AUDIO_RING_MASK] = frame;
    __dmb();
    wr_idx = write_index + 1u;
    return true;
}

bool audio_ring_pop_from_dma_irq(audio_frame_t *frame)
{
    const uint32_t read_index = rd_idx;
    __dmb();
    const uint32_t write_index = wr_idx;

    if (read_index == write_index) {
        return false;
    }

    *frame = ring_frames[read_index & AUDIO_RING_MASK];
    __dmb();
    rd_idx = read_index + 1u;
    return true;
}

uint32_t audio_ring_fill_snapshot(void)
{
    uint32_t read_before;
    uint32_t read_after;
    uint32_t write_index;
    do {
        read_before = rd_idx;
        __dmb();
        write_index = wr_idx;
        __dmb();
        read_after = rd_idx;
    } while (read_before != read_after);

    return (uint32_t)(write_index - read_after);
}

void audio_ring_request_flush(void)
{
    __dmb();
    flush_request = 1u;
}

void audio_ring_flush_from_dma_irq(void)
{
    const uint32_t write_index = wr_idx;
    __dmb();
    rd_idx = write_index;
    __dmb();
}

bool audio_ring_consume_flush_from_dma_irq(void)
{
    if (flush_request == 0u) {
        return false;
    }

    audio_ring_flush_from_dma_irq();
    flush_request = 0u;
    __dmb();
    return true;
}
