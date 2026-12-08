#include <string.h>

#include "tusb.h"
#include "usb_descriptors.h"
#include "usb_ids.h"

#define USB_CONFIG_TOTAL_LEN \
    (TUD_CONFIG_DESC_LEN + UAC2_PLAYBACK_DESC_LEN + TUD_CDC_DESC_LEN)

enum {
    STRING_INDEX_LANGUAGE = 0,
    STRING_INDEX_MANUFACTURER,
    STRING_INDEX_PRODUCT,
    STRING_INDEX_SERIAL,
    STRING_INDEX_CDC,
};

static tusb_desc_device_t const device_descriptor = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = USB_VID_DEV,
    .idProduct = USB_PID_DEV,
    .bcdDevice = 0x0100,
    .iManufacturer = STRING_INDEX_MANUFACTURER,
    .iProduct = STRING_INDEX_PRODUCT,
    .iSerialNumber = STRING_INDEX_SERIAL,
    .bNumConfigurations = 1,
};

static uint8_t const configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(
        1,
        ITF_NUM_TOTAL,
        0,
        USB_CONFIG_TOTAL_LEN,
        0x00,
        100),
    UAC2_PLAYBACK_DESCRIPTOR(),
    TUD_CDC_DESCRIPTOR(
        ITF_NUM_CDC,
        STRING_INDEX_CDC,
        0x82,
        8,
        0x03,
        0x83,
        64),
};

_Static_assert(
    sizeof(configuration_descriptor) == USB_CONFIG_TOTAL_LEN,
    "USB configuration descriptor length mismatch");

static char const * const string_descriptors[] = {
    "",
    "Pico DAC",
    "Pico DAC USB audio development",
    "PICO-DAC-LOCAL",
    "Pico DAC CDC",
};

static uint16_t string_descriptor_buffer[32];

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&device_descriptor;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    return index == 0 ? configuration_descriptor : NULL;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;

    size_t char_count;
    if (index == STRING_INDEX_LANGUAGE) {
        string_descriptor_buffer[1] = 0x0409;
        char_count = 1;
    } else {
        if (index >= sizeof(string_descriptors) / sizeof(string_descriptors[0])) {
            return NULL;
        }

        const char *string = string_descriptors[index];
        char_count = strlen(string);
        if (char_count > (sizeof(string_descriptor_buffer) / sizeof(string_descriptor_buffer[0])) - 1) {
            char_count = (sizeof(string_descriptor_buffer) / sizeof(string_descriptor_buffer[0])) - 1;
        }

        for (size_t i = 0; i < char_count; ++i) {
            string_descriptor_buffer[i + 1] = (uint8_t)string[i];
        }
    }

    string_descriptor_buffer[0] =
        (uint16_t)((TUSB_DESC_STRING << 8) | (2 * char_count + 2));
    return string_descriptor_buffer;
}
