#ifndef VARIO_UART_H
#define VARIO_UART_H

#include <stdint.h>

void uart_init(void);
void uart_puts(const char *s);

// Prints value as 0x plus 8 lowercase hex digits.
void uart_put_hex32(uint32_t value);

#endif
