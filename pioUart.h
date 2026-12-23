
#ifndef PIO_UART_H
#define PIO_UART_H

#include <stdbool.h>
#include <stdint.h>
#include "hardware/pio.h"
#include "rc_options.h"

#ifdef __cplusplus
extern "C" {
#endif

// Default PIO1 / pin configuration
#define UART_PIO    pio1
#define UART_TX_SM  0
#define UART_RX_SM  1
#define UART_RX_PIN 26
#define UART_TX_PIN 27

// Wrapper to initialize both TX (GP26) and RX (GP27) on PIO1
void pio_uart_init(uint baud);

#define my_uart_putc(c) pio_uart_putc(c)
#define my_uart_puts(s) pio_uart_puts(s)
#define my_uart_getc() pio_uart_getc()
#define my_uart_is_readable() pio_uart_readable()
#define my_uart_write_blocking(buf, len) pio_uart_write_blocking(buf, len)
// Read / write helpers
void pio_uart_putc(char c);
void pio_uart_puts(const char *s);
void pio_uart_write_blocking(const char *buf, size_t len);
bool pio_uart_readable(void);
char pio_uart_getc(void);

#ifdef __cplusplus
}
#endif

#endif // PIO_UART_H
