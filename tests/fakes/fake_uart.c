// Host stand-ins for the debug UART: output is discarded.
#include "hal/uart.h"

void uart_init(void) {}

void uart_puts(const char *s) {}

void uart_put_hex32(uint32_t value) {}
