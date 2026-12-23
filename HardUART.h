/*
 * HardUART.h
 *
 *  Created on: Jun 10, 2023
 *      Author: doug
 *     This file contains the definitions for using the hardware UART on GPIO 4 and 5 for CRSF telemetry output to the receiver.
 */

#include "hardware/uart.h"

// UART defines
#define CRSF_UART_RX uart1
#define CRSF_UART_TX uart1
#define CRSF_BAUD_RATE 420000
#define UART_TX_PIN 4   // UART1 is used for telemetry output
#define UART_RX_PIN 5  // UART0 RX pin for CRSF input

#define my_uart_putc(c) uart_putc(CRSF_UART_TX, c)
#define my_uart_puts(s) uart_puts(CRSF_UART_TX, s)
#define my_uart_getc() uart_getc(CRSF_UART_RX)
#define my_uart_is_readable() uart_is_readable(CRSF_UART_RX)
#define my_uart_write_blocking(buf, len) uart_write_blocking(CRSF_UART_TX, buf, len)
 