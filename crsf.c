/*
 * This file implements the core logic for parsing CRSF frames
 * Tested from ELRS Nano receiver running ELRS 4.1.0 firmware
 * using CRSF channel data in packed format (type 0x16)
 * CRSF received values are converted from 0-2047 range to 1000-2000
 */

#include "pico/stdlib.h"
#include "crsf.h"

#define TIMEOUT_US 100  // 100µs is plenty safe for 420k baud (byte = 24µs)

// Global array holding the latest valid channel values (1000–2000 μs typical)
volatile uint16_t RC_Channels[NUM_CHANNELS] = {[0 ... NUM_CHANNELS - 1] = 1500};  // initialise all channels to 1500 (neutral)

uint8_t crc8(const uint8_t *ptr, uint8_t len)
{
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++)
    {
        crc ^= ptr[i];  // XOR the next byte into the CRC
        for (uint8_t j = 0; j < 8; j++)
        {
            // Check if the most significant bit is set
            if (crc & 0x80)
            {
                // Shift and XOR with the CRSF polynomial 0xD5
                crc = (crc << 1) ^ 0xD5;
            }
            else
            {
                // Just shift
                crc <<= 1;
            }
        }
    }
    return crc;
}

void _crsf_decode_channels(const uint8_t *p)
{
    static uint16_t ch[NUM_CHANNELS];

    ch[0] = (((uint16_t)p[3] >> 0) | ((uint16_t)p[4] << 8)) & 0x07FF;
    ch[1] = (((uint16_t)p[4] >> 3) | ((uint16_t)p[5] << 5)) & 0x07FF;
    ch[2] = ((((uint16_t)p[5] >> 6) | ((uint16_t)p[6] << 2)) | ((uint16_t)p[7] << 10)) & 0x07FF;
    ch[3] = (((uint16_t)p[7] >> 1) | ((uint16_t)p[8] << 7)) & 0x07FF;
    ch[4] = (((uint16_t)p[8] >> 4) | ((uint16_t)p[9] << 4)) & 0x07FF;
    ch[5] = ((((uint16_t)p[9] >> 7) | ((uint16_t)p[10] << 1)) | ((uint16_t)p[11] << 9)) & 0x07FF;
    ch[6] = (((uint16_t)p[11] >> 2) | ((uint16_t)p[12] << 6)) & 0x07FF;
    ch[7] = (((uint16_t)p[12] >> 5) | ((uint16_t)p[13] << 3)) & 0x07FF;

    ch[8] = (((uint16_t)p[14] >> 0) | ((uint16_t)p[15] << 8)) & 0x07FF;
    ch[9] = (((uint16_t)p[15] >> 3) | ((uint16_t)p[16] << 5)) & 0x07FF;
    ch[10] = ((((uint16_t)p[16] >> 6) | ((uint16_t)p[17] << 2)) | ((uint16_t)p[18] << 10)) & 0x07FF;
    ch[11] = (((uint16_t)p[18] >> 1) | ((uint16_t)p[19] << 7)) & 0x07FF;
    ch[12] = (((uint16_t)p[19] >> 4) | ((uint16_t)p[20] << 4)) & 0x07FF;
    ch[13] = ((((uint16_t)p[20] >> 7) | ((uint16_t)p[21] << 1)) | ((uint16_t)p[22] << 9)) & 0x07FF;
    ch[14] = (((uint16_t)p[22] >> 2) | ((uint16_t)p[23] << 6)) & 0x07FF;
    ch[15] = (((uint16_t)p[23] >> 5) | ((uint16_t)p[24] << 3)) & 0x07FF;

    // convert 0-2047 range to 1000-2000 typical RC channel range (assuming 11-bit resolution in CRSF)
    for (uint8_t i = 0; i < NUM_CHANNELS; i++)
    {
        RC_Channels[i] = (uint16_t)(((uint32_t)ch[i] * 1000) / 1600 + 880);  // Scale to 1000-2000 range
    }
    RC_new_data_flag = 0;                                                    // Set flag to indicate new data is available for main core
}

void crsf_init(void)
{
#ifdef UART_PIO
    // Initialize PIO UART for CRSF RX
    pio_uart_init(CRSF_BAUD_RATE);

#else
    // Set up our RX UART for incoming CRSF data
    uart_init(CRSF_UART_RX, CRSF_BAUD_RATE);
    gpio_set_function(CRSF_RX_PIN, GPIO_FUNC_UART);
    uart_set_fifo_enabled(CRSF_UART_RX, true);
#endif // PIO_UART
}

// CRSF packet structure for 16 channels
// Frame: [Sync][Len][Type][Payload...][CRC]

void crsf_decode_loop(void)
{
    static uint8_t buffer[26];
    static uint8_t idx = 0;
    uint64_t last_byte_time = 0;

const unsigned int PIN = 5;

    while (true)
    {
        if (my_uart_is_readable())
        {
            uint8_t byte = my_uart_getc();

            last_byte_time = time_us_64();

            // Sync byte for CRSF is 0xC8
            if (idx == 0 && byte != CRSF_SYNC_BYTE)
                continue;  // Wait for sync byte at the start of a packet
            if (idx == 1 && byte != 24)
            {              // Length of channel data should be 22 bytes + 1 type + 1 CRC = 24 total, so length byte should be <= 25
                idx = 0;   // Invalid length, reset to wait for next sync
                continue;
            }
            if (idx == 2 && byte != CRSF_FRAMETYPE_RC_CHANNELS_PACKED)
            {             // We expect type 0x16 for RC Channels Packed
                idx = 0;  // Invalid type, reset to wait for next sync
                continue;
            }

            buffer[idx++] = byte;  // We're in a RC data packet, store it in buffer and move index

            if (idx >= 26)
            {                      // Packet complete
                uint8_t calculated_crc = crc8(&buffer[2], idx - 3);
                if (calculated_crc != buffer[idx - 1])
                {
                    printf("\nCRC Mismatch! Calculated: 0x%02X, Received: 0x%02X\n", calculated_crc, buffer[idx - 1]);
                    idx = 0;  // Reset for next packet
                    continue;
                }
                _crsf_decode_channels(buffer);
                idx = 0;
            }
        }
        else
        {  //  no char in fifo buffer
            if ((time_us_64() - last_byte_time) > TIMEOUT_US)
            {
                // We are in the inter-frame gap.
                idx = 0;
            }
        }
    }
}

/*
* CRSF Telemetry transmission functions
* currently just implement battery voltage
* battery packet format:
* [0xC8] [len=0x0A] [0x08] [V_hi] [V_lo] [I_hi] [I_lo] [mAh2] [mAh1] [mAh0] [%] [CRC8]
*/


#include "hardware/adc.h"
#include "hardware/gpio.h"

void crsf_telemetry_init(void)
{
#ifdef UART_PIO
    // PIO UART is already initialized in crsf_init(), so no additional setup is needed here for telemetry output.
#else
    // Set up our TX UART for outgoing CRSF telemetry data
    // UART1 for telemetry TX
    uart_init(CRSF_UART_TX, CRSF_BAUD_RATE);
    gpio_set_function(CRSF_TX_PIN, GPIO_FUNC_UART);
    uart_set_fifo_enabled(CRSF_UART_TX, true);
#endif // UART_PIO

    // ADC for battery voltage on GP28
    adc_init();
    adc_gpio_init(BATTERY_ADC_GPIO);
    adc_select_input(BATTERY_ADC_CHANNEL);
}

float crsf_read_battery_voltage(void)
{
    // Take a few samples for a little noise reduction
    uint32_t sum = 0;
    for (int i = 0; i < 8; i++) {
        sum += adc_read();
    }
    float raw = sum / 8.0f;

    // Pico ADC: 12-bit, Vref ≈ 3.3 V
    float v_pin = (raw * 3.3f) / 4095.0f;

    // Divider: 10k (from battery) + 3k (to GND) → ratio 13/3
    return v_pin * (13.0f / 3.0f);
}


uint8_t crsf_battery_percent(float voltage_v)
{
    if (voltage_v <= 0.0f) {
        return 0;
    }

    // Auto-detect cell count (2S, 3S, or 4S) from pack voltage
    uint8_t cells;
    if (voltage_v < 6.0f) {
        cells = 1;  // Unlikely, but handle for completeness
    }
    else if (voltage_v < 9.0f) {
        cells = 2;
    } else if (voltage_v < 13.0f) {
        cells = 3;
    } else {
        cells = 4;
    }

    const float v_empty_per_cell = 3.30f;
    const float v_full_per_cell  = 4.20f;

    float v_cell = voltage_v / (float)cells;
    float pct = ((v_cell - v_empty_per_cell) / (v_full_per_cell - v_empty_per_cell)) * 100.0f;

    if (pct < 0.0f) {
        return 0;
    }
    if (pct > 100.0f) {
        return 100;
    }
    return (uint8_t)(pct + 0.5f);       // Round to nearest integer - add .5f so rounding is balanced
}


void crsf_send_battery(uint16_t voltage_dV, uint16_t current_dA,
                       uint32_t capacity_mAh, uint8_t remaining_pct)
{
    uint8_t buf[12];

    buf[0] = CRSF_SYNC_BYTE;          // 0xC8
    buf[1] = 10;                      // length = type + 8 payload + CRC
    buf[2] = CRSF_FRAMETYPE_BATTERY_SENSOR;  // 0x08

    // Voltage (big-endian, 0.1 V units)
    buf[3] = (uint8_t)(voltage_dV >> 8);
    buf[4] = (uint8_t)(voltage_dV & 0xFF);

    // Current (big-endian, 0.1 A units) – 0 if unknown
    buf[5] = (uint8_t)(current_dA >> 8);
    buf[6] = (uint8_t)(current_dA & 0xFF);

    // Capacity used (24-bit big-endian mAh)
    buf[7] = (uint8_t)((capacity_mAh >> 16) & 0xFF);
    buf[8] = (uint8_t)((capacity_mAh >>  8) & 0xFF);
    buf[9] = (uint8_t)( capacity_mAh        & 0xFF);

    // Remaining %
    buf[10] = remaining_pct;

    // CRC over type + payload (bytes 2 … 10)
    buf[11] = crc8(&buf[2], 9);

    // Send the whole frame (NEED to specify the size of the buffer as date contains 0s)
    my_uart_write_blocking(buf, sizeof(buf));
}
