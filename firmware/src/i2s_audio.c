#include "i2s_audio.h"

void i2s_audio_fade_reset(i2s_audio_fade_t *fade)
{
    fade->level_q15 = 0u;
}

void i2s_audio_fade_advance(i2s_audio_fade_t *fade, bool fade_in)
{
    if (fade->level_q15 > I2S_AUDIO_FADE_MAX_Q15) {
        fade->level_q15 = I2S_AUDIO_FADE_MAX_Q15;
    }

    if (fade_in) {
        const uint32_t remaining =
            I2S_AUDIO_FADE_MAX_Q15 - fade->level_q15;
        if (remaining < I2S_AUDIO_FADE_STEP_Q15) {
            fade->level_q15 = I2S_AUDIO_FADE_MAX_Q15;
        } else {
            fade->level_q15 += I2S_AUDIO_FADE_STEP_Q15;
        }
        return;
    }

    if (fade->level_q15 <= I2S_AUDIO_FADE_STEP_Q15) {
        fade->level_q15 = 0u;
    } else {
        fade->level_q15 -= I2S_AUDIO_FADE_STEP_Q15;
    }
}

int32_t i2s_audio_scale_sample(int32_t sample, uint32_t fade_q15)
{
    if (fade_q15 > I2S_AUDIO_FADE_MAX_Q15) {
        fade_q15 = I2S_AUDIO_FADE_MAX_Q15;
    }

    const int64_t scaled =
        ((int64_t)sample * I2S_AUDIO_ATTEN_Q16 * fade_q15) >> 31;
    return (int32_t)scaled;
}

void i2s_pack_frame(int32_t left, int32_t right, uint32_t dst[2])
{
    dst[0] = (uint32_t)right << 8;
    dst[1] = (uint32_t)left << 8;
}
