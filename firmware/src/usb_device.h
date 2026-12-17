#ifndef USB_DEVICE_H_
#define USB_DEVICE_H_

#include <stdbool.h>
#include <stdint.h>

#define USB_UNEXPECTED_SIZE_BIN_COUNT 5u

typedef struct {
    uint64_t rx_bytes_total;
    uint64_t frames_total;
    uint32_t unexpected_pkt_sizes;
    uint32_t overruns;
    int32_t feedback_ppm;
    uint32_t gap_max_us;
    uint32_t gaps_over_2ms;
    uint16_t last_unexpected_size;
    uint32_t unexpected_by_size[USB_UNEXPECTED_SIZE_BIN_COUNT];
} usb_audio_stats_t;

bool usb_audio_stream_active(void);
void usb_audio_feedback_set_rate(uint32_t sample_rate_hz);
usb_audio_stats_t usb_audio_take_stats(void);

#endif
