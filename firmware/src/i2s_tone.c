#include "i2s_tone.h"

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "hardware/regs/pio.h"
#include "hardware/sync.h"
#include "hardware/structs/pio.h"
#include "audio_ring.h"
#include "i2s_audio.h"
#include "i2s_tone.pio.h"
#include "i2s_tone_config.h"
#include "i2s_tone_samples.h"
#include "pico/stdlib.h"
#include "usb_device.h"

#define I2S_BCK_GPIO 2u
#define I2S_LRCK_GPIO 3u
#define I2S_DIN_GPIO 4u
#define I2S_DMA_CHANNEL_COUNT 2u
#define I2S_TONE_START_SILENCE_US 200000u
#define I2S_DMA_IRQ_PRIORITY 0x40u
#define USB_DEVICE_IRQ_PRIORITY 0x80u
#define AUDIO_RING_PREFILL_FRAMES 1536u

static uint32_t silence_buffer[I2S_TONE_WORDS_PER_DMA_BUFFER];
static uint32_t dma_buffers[I2S_DMA_CHANNEL_COUNT][I2S_TONE_WORDS_PER_DMA_BUFFER];
static PIO const i2s_pio = pio0;
static uint i2s_sm;
static uint pio_program_offset;
static uint dma_channels[I2S_DMA_CHANNEL_COUNT];
static uint32_t stream_started_at_us;
static volatile bool tone_active;
static volatile bool tone_test_disabled;
static i2s_audio_fade_t stream_fade;
static volatile i2s_tone_state_t stream_state;
static volatile uint32_t dma_blocks;
static volatile uint32_t max_irq_duration_us;
static volatile uint32_t underruns;
static volatile uint32_t ring_fill_min = UINT32_MAX;
static volatile uint32_t ring_fill_max;
static uint32_t txstall_events;
static bool initialized;

static void dma_irq_handler(void)
{
    const uint32_t started_at_us = time_us_32();
    const uint32_t pending = dma_hw->ints0;

    for (uint channel_index = 0; channel_index < I2S_DMA_CHANNEL_COUNT;
         ++channel_index) {
        const uint channel = dma_channels[channel_index];
        const uint32_t channel_mask = 1u << channel;
        if ((pending & channel_mask) == 0) {
            continue;
        }

        dma_irqn_acknowledge_channel(0, channel);
        ++dma_blocks;

        if (audio_ring_consume_flush_from_dma_irq()) {
            stream_state = I2S_TONE_STATE_PREFILL;
            i2s_audio_fade_reset(&stream_fade);
        }
        const bool audio_stream_active = usb_audio_stream_active();
        if (audio_stream_active) {
            tone_test_disabled = true;
            tone_active = false;
        }

        const uint32_t *source = silence_buffer;
        if (audio_stream_active) {
            const uint32_t ring_fill = audio_ring_fill_snapshot();
            if (ring_fill < ring_fill_min) {
                ring_fill_min = ring_fill;
            }
            if (ring_fill > ring_fill_max) {
                ring_fill_max = ring_fill;
            }

            if (stream_state == I2S_TONE_STATE_PREFILL &&
                ring_fill >= AUDIO_RING_PREFILL_FRAMES) {
                stream_state = I2S_TONE_STATE_RUN;
            }

            if (stream_state == I2S_TONE_STATE_RUN) {
                source = dma_buffers[channel_index];
                for (uint word = 0;
                     word < I2S_TONE_WORDS_PER_DMA_BUFFER;
                     ++word) {
                    dma_buffers[channel_index][word] = 0u;
                }

                uint32_t available_frames = ring_fill;
                if (available_frames > I2S_TONE_FRAMES_PER_DMA_BUFFER) {
                    available_frames = I2S_TONE_FRAMES_PER_DMA_BUFFER;
                }

                if (available_frames <
                    I2S_TONE_FRAMES_PER_DMA_BUFFER) {
                    for (uint32_t frame_index = 0;
                         frame_index < available_frames;
                         ++frame_index) {
                        audio_frame_t frame;
                        if (!audio_ring_pop_from_dma_irq(&frame)) {
                            available_frames = frame_index;
                            break;
                        }

                        const uint32_t fade_level =
                            (stream_fade.level_q15 *
                             (available_frames - frame_index - 1u)) /
                            available_frames;
                        uint32_t *const destination =
                            &dma_buffers[channel_index][frame_index * 2u];
                        i2s_pack_frame(
                            i2s_audio_scale_sample(frame.left, fade_level),
                            i2s_audio_scale_sample(frame.right, fade_level),
                            destination);
                    }

                    ++underruns;
                    stream_state = I2S_TONE_STATE_PREFILL;
                    i2s_audio_fade_reset(&stream_fade);
                } else {
                    for (uint32_t frame_index = 0;
                         frame_index < I2S_TONE_FRAMES_PER_DMA_BUFFER;
                         ++frame_index) {
                        audio_frame_t frame;
                        if (!audio_ring_pop_from_dma_irq(&frame)) {
                            available_frames = frame_index;
                            break;
                        }

                        i2s_audio_fade_advance(&stream_fade, true);
                        uint32_t *const destination =
                            &dma_buffers[channel_index][frame_index * 2u];
                        i2s_pack_frame(
                            i2s_audio_scale_sample(
                                frame.left, stream_fade.level_q15),
                            i2s_audio_scale_sample(
                                frame.right, stream_fade.level_q15),
                            destination);
                    }

                    if (available_frames <
                        I2S_TONE_FRAMES_PER_DMA_BUFFER) {
                        ++underruns;
                        stream_state = I2S_TONE_STATE_PREFILL;
                        i2s_audio_fade_reset(&stream_fade);
                    }
                }
            }
        } else {
            stream_state = I2S_TONE_STATE_PREFILL;
            i2s_audio_fade_reset(&stream_fade);
        }

        if (!audio_stream_active && !tone_test_disabled && tone_active) {
            source = dma_buffers[channel_index];
        }
        dma_channel_set_read_addr(channel, source, false);
        dma_channel_set_trans_count(
            channel, I2S_TONE_WORDS_PER_DMA_BUFFER, false);
    }

    const uint32_t duration_us = time_us_32() - started_at_us;
    if (duration_us > max_irq_duration_us) {
        max_irq_duration_us = duration_us;
    }
}

bool i2s_tone_init(void)
{
    if (clock_get_hz(clk_sys) != I2S_TONE_SYS_CLOCK_HZ) {
        return false;
    }

    i2s_tone_fill_dma_buffer(dma_buffers[0]);
    i2s_tone_fill_dma_buffer(dma_buffers[1]);

    i2s_sm = pio_claim_unused_sm(i2s_pio, true);
    pio_program_offset = pio_add_program(i2s_pio, &i2s_tone_program);

    pio_gpio_init(i2s_pio, I2S_BCK_GPIO);
    pio_gpio_init(i2s_pio, I2S_LRCK_GPIO);
    pio_gpio_init(i2s_pio, I2S_DIN_GPIO);

    pio_sm_config config =
        i2s_tone_program_get_default_config(pio_program_offset);
    sm_config_set_out_pins(&config, I2S_DIN_GPIO, 1);
    sm_config_set_sideset_pins(&config, I2S_BCK_GPIO);
    sm_config_set_out_shift(&config, false, true, 32);
    sm_config_set_fifo_join(&config, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv_int_frac8(
        &config, I2S_TONE_CLKDIV_INT, I2S_TONE_CLKDIV_FRAC8);

    pio_sm_init(i2s_pio, i2s_sm, pio_program_offset, &config);
    pio_sm_set_consecutive_pindirs(
        i2s_pio, i2s_sm, I2S_BCK_GPIO, 2, true);
    pio_sm_set_consecutive_pindirs(
        i2s_pio, i2s_sm, I2S_DIN_GPIO, 1, true);
    pio_sm_clear_fifos(i2s_pio, i2s_sm);
    pio_sm_restart(i2s_pio, i2s_sm);
    pio_sm_clkdiv_restart(i2s_pio, i2s_sm);
    pio_sm_exec(
        i2s_pio,
        i2s_sm,
        pio_encode_jmp(pio_program_offset + i2s_tone_offset_entry_point));

    for (uint word = 0; word < 8; ++word) {
        pio_sm_put(i2s_pio, i2s_sm, 0);
    }

    dma_channels[0] = dma_claim_unused_channel(true);
    dma_channels[1] = dma_claim_unused_channel(true);

    const uint dreq = pio_get_dreq(i2s_pio, i2s_sm, true);
    for (uint channel_index = 0; channel_index < I2S_DMA_CHANNEL_COUNT;
         ++channel_index) {
        const uint channel = dma_channels[channel_index];
        dma_channel_config channel_config =
            dma_channel_get_default_config(channel);
        channel_config_set_transfer_data_size(&channel_config, DMA_SIZE_32);
        channel_config_set_read_increment(&channel_config, true);
        channel_config_set_write_increment(&channel_config, false);
        channel_config_set_dreq(&channel_config, dreq);
        channel_config_set_chain_to(
            &channel_config, dma_channels[(channel_index + 1u) % 2u]);

        dma_channel_configure(
            channel,
            &channel_config,
            &i2s_pio->txf[i2s_sm],
            silence_buffer,
            I2S_TONE_WORDS_PER_DMA_BUFFER,
            false);
        dma_channel_set_irq0_enabled(channel, true);
    }

    irq_add_shared_handler(
        DMA_IRQ_0,
        dma_irq_handler,
        PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
    irq_set_priority(DMA_IRQ_0, I2S_DMA_IRQ_PRIORITY);
    irq_set_priority(USBCTRL_IRQ, USB_DEVICE_IRQ_PRIORITY);
    irq_set_enabled(DMA_IRQ_0, true);

    tone_active = false;
    tone_test_disabled = false;
    i2s_audio_fade_reset(&stream_fade);
    stream_state = I2S_TONE_STATE_PREFILL;
    dma_blocks = 0;
    max_irq_duration_us = 0;
    underruns = 0;
    ring_fill_min = UINT32_MAX;
    ring_fill_max = 0;
    txstall_events = 0;
    stream_started_at_us = time_us_32();
    initialized = true;

    pio_sm_set_enabled(i2s_pio, i2s_sm, true);
    dma_start_channel_mask(1u << dma_channels[0]);
    return true;
}

void i2s_tone_poll(void)
{
    if (!initialized) {
        return;
    }

    if (!tone_active && !tone_test_disabled &&
        (uint32_t)(time_us_32() - stream_started_at_us) >=
            I2S_TONE_START_SILENCE_US) {
        tone_active = true;
    }

    const uint32_t txstall_mask =
        1u << (PIO_FDEBUG_TXSTALL_LSB + i2s_sm);
    if ((i2s_pio->fdebug & txstall_mask) != 0) {
        i2s_pio->fdebug = txstall_mask;
        ++txstall_events;
    }
}

i2s_tone_stats_t i2s_tone_take_stats(void)
{
    const uint32_t interrupt_state = save_and_disable_interrupts();
    const i2s_tone_stats_t stats = {
        .dma_blocks = dma_blocks,
        .max_irq_duration_us = max_irq_duration_us,
        .txstall_events = txstall_events,
        .underruns = underruns,
        .ring_fill_min =
            ring_fill_min == UINT32_MAX ? 0u : ring_fill_min,
        .ring_fill_max =
            ring_fill_min == UINT32_MAX ? 0u : ring_fill_max,
        .tx_fifo_level = (uint8_t)pio_sm_get_tx_fifo_level(i2s_pio, i2s_sm),
        .tone_active = tone_active,
        .state = stream_state,
    };
    max_irq_duration_us = 0;
    ring_fill_min = UINT32_MAX;
    ring_fill_max = 0;
    restore_interrupts(interrupt_state);
    return stats;
}
