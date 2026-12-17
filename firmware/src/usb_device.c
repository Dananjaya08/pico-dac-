#include <inttypes.h>
#include <stdio.h>

#include "audio_ring.h"
#include "hardware/sync.h"
#include "i2s_tone.h"
#include "pico/time.h"
#include "tusb.h"
#include "usb_descriptors.h"
#include "usb_device.h"

#define AUDIO_FRAME_BYTES 6u
#define AUDIO_FEEDBACK_TARGET_FRAMES 2048u
#define AUDIO_FEEDBACK_MAX_CORRECTION_PPM 400
#define AUDIO_FEEDBACK_FILTER_SHIFT 4u

static uint8_t audio_rx_packet[CFG_TUD_AUDIO_FUNC_1_EP_OUT_SZ_MAX];
static volatile bool audio_stream_is_active;
static volatile uint64_t usb_rx_bytes_total;
static volatile uint64_t usb_frames_total;
static volatile uint32_t usb_unexpected_pkt_sizes;
static volatile uint32_t usb_overruns;
static volatile uint32_t usb_gap_max_us;
static volatile uint32_t usb_gaps_over_2ms;
static volatile uint16_t usb_last_unexpected_size;
static volatile uint32_t usb_unexpected_by_size[USB_UNEXPECTED_SIZE_BIN_COUNT];
static volatile uint32_t usb_stream_generation;
static uint32_t usb_last_rx_callback_us;
static bool usb_have_previous_rx_callback;
static uint32_t usb_rx_generation_seen;
static volatile uint32_t feedback_nominal_q16 = 3145728u;
static volatile int32_t feedback_correction_ppm;
static uint32_t feedback_fill_q8;
static bool feedback_fill_initialized;

static bool supported_sample_rate(uint32_t sample_rate);

static void record_unexpected_packet_size(uint16_t size)
{
    ++usb_unexpected_pkt_sizes;
    usb_last_unexpected_size = size;

    uint bin;
    if (size < 48u) {
        bin = 0u;
    } else if (size == 48u) {
        bin = 1u;
    } else if (size < 288u) {
        bin = 2u;
    } else if (size == 288u) {
        bin = 3u;
    } else {
        bin = 4u;
    }
    ++usb_unexpected_by_size[bin];
}

static int32_t decode_pcm24_le(const uint8_t *sample)
{
    const uint32_t value =
        (uint32_t)sample[0] |
        ((uint32_t)sample[1] << 8) |
        ((uint32_t)sample[2] << 16);

    if ((value & 0x800000u) != 0u) {
        return (int32_t)(value & 0x7fffffu) - 0x800000;
    }

    return (int32_t)value;
}

static bool supported_sample_rate(uint32_t sample_rate)
{
    return sample_rate == 44100 || sample_rate == 48000;
}

static uint32_t audio_feedback_nominal_q16(uint32_t sample_rate_hz)
{
    return (uint32_t)(((uint64_t)sample_rate_hz << 16) / 1000u);
}

static void reset_audio_feedback_controller(uint32_t sample_rate_hz)
{
    feedback_nominal_q16 = audio_feedback_nominal_q16(sample_rate_hz);
    feedback_correction_ppm = 0;
    feedback_fill_q8 = audio_ring_fill_snapshot() << 8;
    feedback_fill_initialized = true;
    (void)tud_audio_fb_set(feedback_nominal_q16);
}

void usb_audio_feedback_set_rate(uint32_t sample_rate_hz)
{
    if (supported_sample_rate(sample_rate_hz)) {
        reset_audio_feedback_controller(sample_rate_hz);
    }
}

void tud_audio_feedback_params_cb(
    uint8_t func_id,
    uint8_t alt_itf,
    audio_feedback_params_t *feedback_param)
{
    (void)func_id;
    (void)alt_itf;

    const uint32_t sample_rate_hz = i2s_tone_requested_rate_hz();
    feedback_param->method = AUDIO_FEEDBACK_METHOD_FREQUENCY_FIXED;
    feedback_param->sample_freq = sample_rate_hz;
    feedback_param->frequency.mclk_freq = 150000000u;
    reset_audio_feedback_controller(sample_rate_hz);
}

TU_ATTR_FAST_FUNC void tud_audio_feedback_interval_isr(
    uint8_t func_id,
    uint32_t frame_number,
    uint8_t interval_shift)
{
    (void)frame_number;
    (void)interval_shift;
    if (func_id != 0u || !audio_stream_is_active) {
        return;
    }

    const uint32_t fill_q8 = audio_ring_fill_snapshot() << 8;
    if (!feedback_fill_initialized) {
        feedback_fill_q8 = fill_q8;
        feedback_fill_initialized = true;
    } else {
        const int32_t fill_delta_q8 =
            (int32_t)fill_q8 - (int32_t)feedback_fill_q8;
        feedback_fill_q8 = (uint32_t)(
            (int32_t)feedback_fill_q8 +
            fill_delta_q8 / (1u << AUDIO_FEEDBACK_FILTER_SHIFT));
    }

    const int32_t fill_error_q8 =
        (int32_t)(AUDIO_FEEDBACK_TARGET_FRAMES << 8) -
        (int32_t)feedback_fill_q8;
    int32_t correction_ppm = fill_error_q8 / 256;
    if (correction_ppm > AUDIO_FEEDBACK_MAX_CORRECTION_PPM) {
        correction_ppm = AUDIO_FEEDBACK_MAX_CORRECTION_PPM;
    } else if (correction_ppm < -AUDIO_FEEDBACK_MAX_CORRECTION_PPM) {
        correction_ppm = -AUDIO_FEEDBACK_MAX_CORRECTION_PPM;
    }
    feedback_correction_ppm = correction_ppm;

    const uint32_t nominal_q16 = feedback_nominal_q16;
    const int32_t correction_q16 =
        ((int32_t)nominal_q16 * correction_ppm) / 1000000;
    (void)tud_audio_fb_set(
        (uint32_t)((int32_t)nominal_q16 + correction_q16));
}

void tud_control_request_debug_cb(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    (void)rhport;

    if (TU_U16_HIGH(request->wValue) != AUDIO20_CS_CTRL_SAM_FREQ) {
        return;
    }

    printf(
        "USB UAC2 clock EP0 bmRequestType=0x%02x"
        " bRequest=0x%02x wValue=0x%04x wIndex=0x%04x wLength=%u\r\n",
        (unsigned)request->bmRequestType,
        (unsigned)request->bRequest,
        (unsigned)request->wValue,
        (unsigned)request->wIndex,
        (unsigned)request->wLength);
}

static bool audio_clock_get_request(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    const uint8_t selector = TU_U16_HIGH(request->wValue);

    if (selector == AUDIO20_CS_CTRL_SAM_FREQ) {
        if (request->bRequest == AUDIO20_CS_REQ_CUR) {
            const uint32_t requested_rate_hz =
                i2s_tone_requested_rate_hz();
            audio20_control_cur_4_t current = {
                .bCur = (int32_t)tu_htole32(requested_rate_hz),
            };
            const bool queued = tud_audio_buffer_and_schedule_control_xfer(
                rhport, request, &current, sizeof(current));
            printf(
                "USB rate GET_CUR requested=%" PRIu32 " response=%s\r\n",
                requested_rate_hz,
                queued ? "queued" : "failed");
            return queued;
        }

        if (request->bRequest == AUDIO20_CS_REQ_RANGE) {
            audio20_control_range_4_n_t(2) range = {
                .wNumSubRanges = tu_htole16(2),
            };
            range.subrange[0].bMin = (int32_t)tu_htole32(44100);
            range.subrange[0].bMax = (int32_t)tu_htole32(44100);
            range.subrange[0].bRes = 0;
            range.subrange[1].bMin = (int32_t)tu_htole32(48000);
            range.subrange[1].bMax = (int32_t)tu_htole32(48000);
            range.subrange[1].bRes = 0;

            const bool queued = tud_audio_buffer_and_schedule_control_xfer(
                rhport, request, &range, sizeof(range));
            printf(
                "USB rate GET_RANGE values=44100,48000 response=%s\r\n",
                queued ? "queued" : "failed");
            return queued;
        }
    }

    if (selector == AUDIO20_CS_CTRL_CLK_VALID &&
        request->bRequest == AUDIO20_CS_REQ_CUR) {
        audio20_control_cur_1_t valid = {.bCur = 1};
        const bool queued = tud_audio_buffer_and_schedule_control_xfer(
            rhport, request, &valid, sizeof(valid));
        printf("USB rate GET_VALID value=1 response=%s\r\n", queued ? "queued" : "failed");
        return queued;
    }

    printf(
        "USB rate GET rejected selector=%u request=%u\r\n",
        (unsigned)selector,
        (unsigned)request->bRequest);
    return false;
}

static bool audio_clock_set_request(
    uint8_t rhport,
    tusb_control_request_t const *request,
    uint8_t const *buffer)
{
    (void)rhport;

    const uint8_t selector = TU_U16_HIGH(request->wValue);
    if (selector != AUDIO20_CS_CTRL_SAM_FREQ ||
        request->bRequest != AUDIO20_CS_REQ_CUR ||
        request->wLength != sizeof(audio20_control_cur_4_t)) {
        printf(
            "USB rate SET data_rate=unavailable result=rejected"
            " selector=%u request=%u length=%u\r\n",
            (unsigned)selector,
            (unsigned)request->bRequest,
            (unsigned)request->wLength);
        return false;
    }

    const audio20_control_cur_4_t *current =
        (audio20_control_cur_4_t const *)buffer;
    const uint32_t requested =
        tu_le32toh((uint32_t)current->bCur);
    printf("USB rate SET requested=%" PRIu32 "\r\n", requested);

    if (!supported_sample_rate(requested) ||
        !i2s_tone_request_sample_rate(requested)) {
        printf("USB rate SET rejected=%" PRIu32 "\r\n", requested);
        return false;
    }

    printf("USB rate SET accepted=%" PRIu32 "\r\n", requested);
    usb_audio_feedback_set_rate(requested);
    return true;
}

bool tud_audio_get_req_entity_cb(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    const uint8_t entity = TU_U16_HIGH(request->wIndex);
    if (entity == UAC2_ENTITY_CLOCK) {
        return audio_clock_get_request(rhport, request);
    }

    printf(
        "USB audio GET unsupported entity=%u selector=%u\r\n",
        (unsigned)entity,
        (unsigned)TU_U16_HIGH(request->wValue));
    return false;
}

bool tud_audio_set_req_entity_cb(
    uint8_t rhport,
    tusb_control_request_t const *request,
    uint8_t *buffer)
{
    const uint8_t entity = TU_U16_HIGH(request->wIndex);
    if (entity == UAC2_ENTITY_CLOCK) {
        return audio_clock_set_request(rhport, request, buffer);
    }

    const uint8_t selector = TU_U16_HIGH(request->wValue);
    if (selector == AUDIO20_CS_CTRL_SAM_FREQ &&
        request->bRequest == AUDIO20_CS_REQ_CUR &&
        request->wLength == sizeof(audio20_control_cur_4_t)) {
        const audio20_control_cur_4_t *current =
            (audio20_control_cur_4_t const *)buffer;
        const uint32_t requested =
            tu_le32toh((uint32_t)current->bCur);
        printf(
            "USB rate SET data_rate=%" PRIu32
            " result=rejected reason=entity_%u\r\n",
            requested,
            (unsigned)entity);
        return false;
    }

    printf(
        "USB audio SET unsupported entity=%u selector=%u result=rejected\r\n",
        (unsigned)entity,
        (unsigned)selector);
    return false;
}

bool tud_audio_rx_done_isr(
    uint8_t rhport,
    uint16_t n_bytes_received,
    uint8_t func_id,
    uint8_t ep_out,
    uint8_t cur_alt_setting)
{
    (void)rhport;
    (void)ep_out;

    const uint32_t stream_generation = usb_stream_generation;
    if (stream_generation != usb_rx_generation_seen) {
        usb_rx_generation_seen = stream_generation;
        usb_have_previous_rx_callback = false;
    }

    const uint32_t callback_time_us = time_us_32();
    if (usb_have_previous_rx_callback) {
        const uint32_t gap_us = callback_time_us - usb_last_rx_callback_us;
        if (gap_us > usb_gap_max_us) {
            usb_gap_max_us = gap_us;
        }
        if (gap_us > 2000u) {
            ++usb_gaps_over_2ms;
        }
    }
    usb_last_rx_callback_us = callback_time_us;
    usb_have_previous_rx_callback = true;

    if (func_id >= CFG_TUD_AUDIO) {
        ++usb_unexpected_pkt_sizes;
        return true;
    }

    usb_rx_bytes_total += n_bytes_received;
    const bool packet_size_unexpected =
        (n_bytes_received % AUDIO_FRAME_BYTES) != 0u ||
        n_bytes_received > sizeof(audio_rx_packet);
    if (packet_size_unexpected) {
        record_unexpected_packet_size(n_bytes_received);
    }
    if (n_bytes_received > sizeof(audio_rx_packet)) {
        (void)tud_audio_n_clear_ep_out_ff(func_id);
        return true;
    }

    const uint16_t bytes_read =
        tud_audio_n_read(func_id, audio_rx_packet, n_bytes_received);
    if (bytes_read != n_bytes_received && !packet_size_unexpected) {
        record_unexpected_packet_size(n_bytes_received);
    }

    const uint16_t complete_bytes =
        (uint16_t)(bytes_read - (bytes_read % AUDIO_FRAME_BYTES));
    bool packet_overran_ring = false;
    for (uint16_t offset = 0; offset < complete_bytes;
         offset += AUDIO_FRAME_BYTES) {
        const audio_frame_t frame = {
            .left = decode_pcm24_le(&audio_rx_packet[offset]),
            .right = decode_pcm24_le(&audio_rx_packet[offset + 3u]),
        };
        ++usb_frames_total;

        if (cur_alt_setting == 1u && audio_stream_is_active &&
            !audio_ring_push_from_usb_isr(frame)) {
            packet_overran_ring = true;
        }
    }

    if (packet_overran_ring) {
        ++usb_overruns;
    }
    return true;
}

bool tud_audio_set_itf_cb(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    (void)rhport;

    const uint8_t interface_number = (uint8_t)tu_le16toh(request->wIndex);
    const uint8_t alternate_setting = (uint8_t)tu_le16toh(request->wValue);
    printf(
        "USB set_interface itf=%u alt=%u\r\n",
        (unsigned)interface_number,
        (unsigned)alternate_setting);

    if (interface_number != ITF_NUM_AUDIO_STREAMING ||
        alternate_setting > 1u) {
        return false;
    }

    if (alternate_setting == 0u) {
        ++usb_stream_generation;
        audio_stream_is_active = false;
        audio_ring_request_flush();
    } else {
        ++usb_stream_generation;
        audio_ring_request_flush();
        audio_stream_is_active = true;
        usb_audio_feedback_set_rate(i2s_tone_requested_rate_hz());
    }
    return true;
}

bool tud_audio_set_itf_close_ep_cb(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    (void)rhport;

    const uint8_t interface_number = (uint8_t)tu_le16toh(request->wIndex);
    if (interface_number == ITF_NUM_AUDIO_STREAMING) {
        audio_stream_is_active = false;
        audio_ring_request_flush();
    }
    return true;
}

void tud_mount_cb(void)
{
    audio_stream_is_active = false;
    audio_ring_request_flush();
    reset_audio_feedback_controller(i2s_tone_requested_rate_hz());
    printf("USB mount\r\n");
}

void tud_umount_cb(void)
{
    ++usb_stream_generation;
    audio_stream_is_active = false;
    audio_ring_request_flush();
    printf("USB unmount\r\n");
}

void tud_suspend_cb(bool remote_wakeup_en)
{
    ++usb_stream_generation;
    audio_stream_is_active = false;
    audio_ring_request_flush();
    printf("USB suspend remote_wakeup=%u\r\n", remote_wakeup_en ? 1u : 0u);
}

void tud_resume_cb(void)
{
    audio_stream_is_active = false;
    audio_ring_request_flush();
    printf("USB resume\r\n");
}

bool usb_audio_stream_active(void)
{
    return audio_stream_is_active;
}

usb_audio_stats_t usb_audio_take_stats(void)
{
    const uint32_t interrupt_state = save_and_disable_interrupts();
    usb_audio_stats_t stats = {
        .rx_bytes_total = usb_rx_bytes_total,
        .frames_total = usb_frames_total,
        .unexpected_pkt_sizes = usb_unexpected_pkt_sizes,
        .overruns = usb_overruns,
        .feedback_ppm = feedback_correction_ppm,
        .gap_max_us = usb_gap_max_us,
        .gaps_over_2ms = usb_gaps_over_2ms,
        .last_unexpected_size = usb_last_unexpected_size,
    };
    for (uint bin = 0; bin < USB_UNEXPECTED_SIZE_BIN_COUNT; ++bin) {
        stats.unexpected_by_size[bin] = usb_unexpected_by_size[bin];
        usb_unexpected_by_size[bin] = 0u;
    }
    usb_gap_max_us = 0u;
    usb_gaps_over_2ms = 0u;
    restore_interrupts(interrupt_state);
    return stats;
}

void tud_cdc_rx_cb(uint8_t interface_number)
{
    uint8_t buffer[64];

    while (tud_cdc_n_available(interface_number) > 0) {
        const uint32_t count =
            tud_cdc_n_read(interface_number, buffer, sizeof(buffer));
        if (count == 0) {
            break;
        }

        const uint32_t written =
            tud_cdc_n_write(interface_number, buffer, count);
        if (written != count) {
            printf("CDC echo incomplete received=%" PRIu32 " written=%" PRIu32 "\r\n",
                   count,
                   written);
        }
        tud_cdc_n_write_flush(interface_number);
    }
}
