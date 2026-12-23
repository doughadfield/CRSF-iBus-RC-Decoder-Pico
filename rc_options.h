/*
 * rc_options.h
 *
 *  Created on: Jun 10, 2023
 *      Author: doug
 * 
 * Put all compile-time options in this file.
 * This file is included by all source files,
 * so any options defined here will be available to all source files.
 */

#ifndef RC_OPTIONS_H_
#define RC_OPTIONS_H_

// #define DEBUG  // Enable debug print statements (comment out to disable)
#ifdef DEBUG
    #include <stdio.h>
#else
    #define printf(fmt, ...) ((void)0)  // Disable printf when DEBUG is not defined
#endif // DEBUG

#define CRSF     // Receiver is CRSF protocol
#ifdef CRSF
#include "crsf.h"
#else
    #define IBUS    // Receiver is iBus protocol (comment out if using CRSF, as code is currently set up to use either CRSF or iBus,
                    //but not both at the same time)
    #include "ibus.h"
#endif

#define VBAT 28  // Analog input for battery voltage monitoring

#define RGBLED  // Enable use of on-board RGB LED for status indication (uses PIO program to control LED blinking)

// #define I2C_ENABLE   // Uncomment to enable I2C for controlling PCA9685 board (comment out if using PIO UART on GPIO 26 and 27 instead)
#ifdef I2C_ENABLE
#include "pca9685.h"
#include "HardUART.h"  // If using I2C, use hardware UART on GPIO 4 and 5 for CRSF telemetry output to receiver
#else
#include "pioUart.h"    // If not using I2C, use PIO UART on GPIO 26 and 27 for CRSF telemetry output to receiver
#endif // I2C_ENABLE

#endif /* RC_OPTIONS_H_ */