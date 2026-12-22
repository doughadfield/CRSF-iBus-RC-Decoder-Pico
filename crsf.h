#ifndef CRSF_H
#define CRSF_H

#include <stdlib.h>
#include <stdint.h>
#include "rc_options.h"

#define TELEMETRY  // Enable telemetry output

// UART defines
#define CRSF_UART_RX uart1
#define CRSF_UART_TX uart1
#define CRSF_BAUD_RATE 420000
#define CRSF_TX_PIN 4   // UART1 is used for telemetry output
#define CRSF_RX_PIN 5  // UART0 RX pin for CRSF input
#define ARM_CHANNEL 5  // Channel number for motor arming switch

// CRSF defines
#define CRSF_MAX_LENGTH 64    // CRSF Maximum packet Length
#define NUM_CHANNELS 16  // Maximum number of channels in CRSF payload

#define CRSF_SYNC_BYTE 0xC8
#define CRSF_FRAMETYPE_RC_CHANNELS_PACKED  0x16

#define CRSF_TYPE_BATTERY 0x08      // CRSF frame type for battery sensor data
#define CRSF_BATTERY_FRAME_SIZE 12  // size of buffer to hold a CRSF battery frame (header + length + type + payload + CRC)

void crsf_init(void);
void crsf_decode_loop(void);

// Global array holding the latest valid channel values (1000–2000 μs typical)
extern volatile uint16_t RC_Channels[NUM_CHANNELS];

// Flag to indicate new valid data is available (optional - for main core polling)
extern volatile uint8_t RC_new_data_flag;

// CRSF Telemetry transmission functions

// ADC for battery
#define BATTERY_ADC_GPIO    28         // GP28 = ADC2
#define BATTERY_ADC_CHANNEL 2

#define CRSF_FRAMETYPE_BATTERY_SENSOR      0x08

// Telemetry
void crsf_telemetry_init(void);
void crsf_send_battery(uint16_t voltage_dV, uint16_t current_dA,
                       uint32_t capacity_mAh, uint8_t remaining_pct);
float  crsf_read_battery_voltage(void);   // returns volts
uint8_t crsf_battery_percent(float voltage_v);  // auto-detect 2S/3S/4S LiPo (0-100%)

#endif  // CRSF_H
