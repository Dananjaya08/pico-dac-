#include <inttypes.h>
#include <stdio.h>

#include "tusb.h"
#include "usb_descriptors.h"

static uint32_t current_sample_rate = 44100;
static uint8_t audio_discard_buffer[CFG_TUD_AUDIO_FUNC_1_EP_OUT_SZ_MAX];

static bool supported_sample_rate(uint32_t sample_rate)
{
    return sample_rate == 44100 || sample_rate == 48000;
}

static bool audio_clock_get_request(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    const uint8_t selector = TU_U16_HIGH(request->wValue);

    if (selector == AUDIO20_CS_CTRL_SAM_FREQ) {
        if (request->bRequest == AUDIO20_CS_REQ_CUR) {
            audio20_control_cur_4_t current = {
                .bCur = (int32_t)tu_htole32(current_sample_rate),
            };
            const bool queued = tud_audio_buffer_and_schedule_control_xfer(
                rhport, request, &current, sizeof(current));
            printf(
                "USB rate GET_CUR current=%" PRIu32 " response=%s\r\n",
                current_sample_rate,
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
            "USB rate SET rejected selector=%u request=%u length=%u\r\n",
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

    if (!supported_sample_rate(requested)) {
        printf("USB rate SET rejected=%" PRIu32 "\r\n", requested);
        return false;
    }

    current_sample_rate = requested;
    printf("USB rate SET accepted=%" PRIu32 "\r\n", current_sample_rate);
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

    printf(
        "USB audio SET unsupported entity=%u selector=%u\r\n",
        (unsigned)entity,
        (unsigned)TU_U16_HIGH(request->wValue));
    return false;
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

    return interface_number == ITF_NUM_AUDIO_STREAMING &&
        alternate_setting <= 1;
}

bool tud_audio_set_itf_close_ep_cb(
    uint8_t rhport,
    tusb_control_request_t const *request)
{
    (void)rhport;
    (void)request;
    return true;
}

void tud_mount_cb(void)
{
    printf("USB mount\r\n");
}

void tud_umount_cb(void)
{
    printf("USB unmount\r\n");
}

void tud_suspend_cb(bool remote_wakeup_en)
{
    printf("USB suspend remote_wakeup=%u\r\n", remote_wakeup_en ? 1u : 0u);
}

void tud_resume_cb(void)
{
    printf("USB resume\r\n");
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

void usb_audio_discard_task(void)
{
    if (tud_audio_available() > 0) {
        tud_audio_read(audio_discard_buffer, sizeof(audio_discard_buffer));
    }
}
