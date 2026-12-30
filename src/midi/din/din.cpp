#include "din.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"

namespace din {

constexpr unsigned SIZE = 1024;
static uint8_t queue[SIZE];
static unsigned head = 0, tail = 0;

void start(uint8_t txPin) {
    uart_init(uart0, 31250);
    gpio_set_function(txPin, GPIO_FUNC_UART);
}

void update() {
    while (head != tail && uart_is_writable(uart0)) uart_get_hw(uart0)->dr = queue[tail++ % SIZE];
}

void write(const uint8_t *bytes, unsigned length) {
    while (SIZE - (head - tail) < length) update();  // slow, but it always moves on
    for (unsigned i = 0; i < length; i++) queue[head++ % SIZE] = bytes[i];
}

}  // namespace din
