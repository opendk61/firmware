#include <string.h>
#include "pico/unique_id.h"
#include "tusb.h"

// 1209:0001 is an official test ID (pid.codes), for personal use only.
static const tusb_desc_device_t device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x1209,
    .idProduct = 0x0001,
    .bcdDevice = 0x0001,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};
uint8_t const *tud_descriptor_device_cb(void) { return (uint8_t const *)&device; }

enum { ITF_MIDI = 0, ITF_MIDI_STREAMING, ITF_TOTAL };
#define TOTAL_LENGTH (TUD_CONFIG_DESC_LEN + TUD_MIDI_DESC_LEN)
static const uint8_t configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_TOTAL, 0, TOTAL_LENGTH, 0, 100),
    TUD_MIDI_DESCRIPTOR(ITF_MIDI, 0, 0x01, 0x81, 64),
};
uint8_t const *tud_descriptor_configuration_cb(uint8_t index) {
    (void)index;
    return configuration;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;
    static uint16_t out[33];
    char serial[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 1];
    const char *text;
    size_t n;
    switch (index) {
    case 0:
        out[1] = 0x0409;
        out[0] = (TUSB_DESC_STRING << 8) | 4;
        return out;
    case 1: text = "DIY"; break;
    case 2: text = "OpenDK61"; break;  // the editor finds the device by this name
    case 3:
        pico_get_unique_board_id_string(serial, sizeof serial);
        text = serial;
        break;
    default: return NULL;
    }
    n = strlen(text);
    if (n > 32) n = 32;
    for (size_t i = 0; i < n; i++) out[1 + i] = text[i];
    out[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return out;
}
