
#include "pioUart.h"
#include "hardware/clocks.h"
#include "pioUart.pio.h"
#include "pico/stdlib.h"

void pio_uart_tx_init(PIO pio, uint sm, uint offset, uint pin_tx, uint baud)
{
    // Tell PIO to initially drive output-high on the selected pin, then map PIO to it
    pio_sm_set_pins_with_mask(pio, sm, 1u << pin_tx, 1u << pin_tx);
    pio_sm_set_pindirs_with_mask(pio, sm, 1u << pin_tx, 1u << pin_tx);
    pio_gpio_init(pio, pin_tx);

    pio_sm_config c = uart_tx_program_get_default_config(offset);

    // Shift right (LSB first), no autopull
    sm_config_set_out_shift(&c, true, false, 32);

    // Map both OUT and SIDE-SET to the TX pin
    sm_config_set_out_pins(&c, pin_tx, 1);
    sm_config_set_sideset_pins(&c, pin_tx);

    // Join the FIFOs into an 8-word deep TX FIFO (we don't need RX on this SM)
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);

    // 8 PIO clock cycles per bit
    float div = (float)clock_get_hz(clk_sys) / (8 * baud);
    sm_config_set_clkdiv(&c, div);

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}

void pio_uart_rx_init(PIO pio, uint sm, uint offset, uint pin_rx, uint baud)
{
    pio_sm_set_consecutive_pindirs(pio, sm, pin_rx, 1, false);
    pio_gpio_init(pio, pin_rx);
    gpio_pull_up(pin_rx); // Keep RX line high when nothing is connected

    pio_sm_config c = uart_rx_program_get_default_config(offset);

    // Shift right (LSB first), no autopush
    sm_config_set_in_shift(&c, true, false, 32);

    // Map IN pin and JMP pin to the RX pin
    sm_config_set_in_pins(&c, pin_rx);
    sm_config_set_jmp_pin(&c, pin_rx);

    // Join the FIFOs into an 8-word deep RX FIFO
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);

    // 8 PIO clock cycles per bit
    float div = (float)clock_get_hz(clk_sys) / (8 * baud);
    sm_config_set_clkdiv(&c, div);

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}

// Single wrapper to initialize both TX (GP26) and RX (GP27) on PIO1
void pio_uart_init(uint baud) {
    uint tx_offset = pio_add_program(UART_PIO, &uart_tx_program);
    uint rx_offset = pio_add_program(UART_PIO, &uart_rx_program);

    pio_uart_tx_init(UART_PIO, UART_TX_SM, tx_offset, UART_TX_PIN, baud);
    pio_uart_rx_init(UART_PIO, UART_RX_SM, rx_offset, UART_RX_PIN, baud);
}

// --- Read / Write Helpers ---

void pio_uart_putc(char c) {
    pio_sm_put_blocking(UART_PIO, UART_TX_SM, (uint32_t)c);
}

// only for null-terminated strings - use pio_uart_write_blocking() for binary data
void pio_uart_puts(const char *s) {
    while (*s) {
        pio_sm_put_blocking(UART_PIO, UART_TX_SM, (uint32_t)*s++);
    }
}

// Write a buffer of specified length to the TX FIFO (use for binary data, including null bytes)
void pio_uart_write_blocking(const char *buf, size_t len) {
    for (size_t i = 0; i < len; i++) {
        pio_sm_put_blocking(UART_PIO, UART_TX_SM, (uint32_t)buf[i]);
    }
}

bool pio_uart_readable(void) {
    return !pio_sm_is_rx_fifo_empty(UART_PIO, UART_RX_SM);
}

char pio_uart_getc(void) {
    // 8-bit read from the top byte of the 32-bit RX FIFO (since we shift right)
    io_rw_8 *rxfifo_shift = (io_rw_8 *)&UART_PIO->rxf[UART_RX_SM] + 3;
    while (pio_sm_is_rx_fifo_empty(UART_PIO, UART_RX_SM)) {
        tight_loop_contents();
    }
    return (char)*rxfifo_shift;
}
