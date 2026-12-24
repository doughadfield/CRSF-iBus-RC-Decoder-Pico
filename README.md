RPi Pico version of Radio Control RX decoder for brushed motor driven vehicles and aircraft.
Decodes CRSF and iBus data streams from receiver (ELRS receiver running Crossfire protocol, or any receiver running iBus). Decodes up to 16 channels and outputs servo, switch or DC Brushed motor outputs for controlling air and ground models.

This code is written for the RPi RP2040 microcontroller typically packaged as "RP2040-zero" tiny dev boards from china (with USB-C connector etc. These can make very lightweight and powerful decoder controllers.

Motor control outputs a PWM signal between 0 and 100% duty cycle, at about 10khz, for driving most DC brushed motors via a motor driver chip (like TB6612FNG etc) or simple mosfet if you're building a tiny aeroplane.
It's a modernised version of my previous iBus decoder project originally written for Arduino Nano (Atmel ATMEGA328P) but now running on the much more capable RP2040.

Using CRSF enables sending of telemetry packets back to the transmitter, so Battery voltage and percentage is now implemented, using the ADC input of the RP2040 to measure battery supply (via a resistor divider).

A further addition is a PIO based UART for bidirectional connection to the CRSF receiver, which can now sit on pins 26 and 27, freeing up 4 and 5 for PWM outputs. If pins 26 and 27 are needed for I2C interface, UART1 on pins 4 and 5 can be enabled via conditional compilation.

The main source file is RC_Decoder.c - here's a copy of the header text from that file:

/*
 * RC_Decoder.c
 *
 * Receives channel data from an RC receiver and uses it to control servos, motors and switches
 * via both the internal PWM hardware and an optional external PCA9685 board (to extend the number of available outputs).
 * Also includes examples of using the PIO for blinking an LED and using timers.
 *
 * Supports both iBus and CRSF receivers (selectable via #define at top of file).
 *
 * Pinouts for RP2040:
 * 0-3: PWM outputs to servos (GPIO 0,1 on slice 0; 2,3 on slice 1)
 * 4,5: UART1 (TX,RX) or PWM outputs to servos/motors if using PIO UART on pins 26,27 (GPIO 4,5 on slice 2)
 * 6-15: PWM outputs to servos (GPIO 6,7 on slice 3; 8,9 on slice 4; 10,11 on slice 5; 12,13 on slice 6; 14,15 on slice 7)
 * 16: onboard RGB LED (dedicated - no external pin)
 * 17-25 are via solder pads on bottom of board, repeating servo outputs from pins 0-15 (unused by default)
 * 26,27: pio UART for CRSF or I2C1 for optional PCA9685 board.
 * 28: Analog input for battery voltage telemetry (if using CRSF - Telemetry not implemented for iBus yet).
 * 29: UART0 (RX) for alternative Receiver input (if not using PIO UART on pins 26,27).
 *          Otherwise can be used as analog input for future battery current detector (not implemented yet).
 *
 * specific whole slices can be set for brushed motor ESC control if desired
 *               faster update rate, full pwm range (0-100% duty cycle)
 *               Motors can be bi-directional, in which case use A and B outputs on same slice for each motor,
 *               with A as forward and B as reverse)
 * version 0.9
 */
 
