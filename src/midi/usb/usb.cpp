#include "usb.h"
#include "tusb.h"

namespace usb {

// USB wraps MIDI in packets of four: a code and up to three bytes.
struct Packet {
    uint8_t b[4];
};
constexpr unsigned SIZE = 256;
static Packet queue[SIZE];
static unsigned head = 0, tail = 0;

static void sendQueue() {
    if (!tud_mounted()) tail = head;  // nobody is listening: do not pile up
    while (head != tail && tud_midi_packet_write(queue[tail % SIZE].b)) tail++;
}

void start() { tusb_init(); }
void update() {
    tud_task();
    sendQueue();
}

void write(const uint8_t *message, unsigned length) {
    unsigned packets = (length + 2) / 3;
    if (SIZE - (head - tail) < packets) update();
    if (SIZE - (head - tail) < packets) return;  // better nothing than half a message
    bool sysex = message[0] == 0xF0;
    for (unsigned i = 0; i < length; i += 3) {
        unsigned left = length - i;
        uint8_t code = !sysex ? message[0] >> 4 : left > 3 ? 0x4 : 0x4 + left;  // 5, 6, 7 = end
        queue[head++ % SIZE] = {
            {code, message[i], left > 1 ? message[i + 1] : (uint8_t)0, left > 2 ? message[i + 2] : (uint8_t)0}};
    }
    sendQueue();
}

bool read(uint8_t &byte) {
    static const uint8_t LENGTH[16] = {0, 0, 2, 3, 3, 1, 2, 3, 3, 3, 3, 3, 2, 2, 3, 1};
    static uint8_t packet[4];
    static unsigned position = 0, length = 0;
    while (position == length) {
        if (!tud_midi_available() || !tud_midi_packet_read(packet)) return false;
        length = LENGTH[packet[0] & 0x0F];
        position = 0;
    }
    byte = packet[++position];
    return true;
}

}  // namespace usb
