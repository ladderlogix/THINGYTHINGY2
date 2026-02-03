/*
 * Copyright (c) 2023, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "ti_msp_dl_config.h"

// Glitching framework configuration
#define TRIGGER_DELAY (320)
#define HEARTBEAT_INTERVAL (1000)    // Heartbeat every N iterations
#define GLITCH_ATTEMPT_DELAY (50000) // Delay between glitch attempts

/**
 * Helper function to print a string via UART
 */
void print_uart(const char* str)
{
    while (*str) {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, *str);
        str++;
    }
}

/**
 * Simple integer to string conversion and print
 */
void print_uint32(uint32_t value)
{
    char buffer[11];
    int i = 0;

    if (value == 0) {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, '0');
        return;
    }

    while (value > 0) {
        buffer[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i > 0) {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, buffer[--i]);
    }
}

int main(void)
{
    SYSCFG_DL_init();

    // Initialize trigger pin to low
    DL_GPIO_clearPins(GPIO_GRP_0_PORT, GPIO_GRP_0_TRIGGER_PIN_PIN);

    // Startup banner
    print_uart("\r\n=== EMFI Glitching Framework ===\r\n");
    print_uart("Ready for glitch attempts\r\n\r\n");

    uint32_t attempt_number = 0;

    while (1) {
        // Print attempt header
        print_uart("ATTEMPT:");
        print_uint32(attempt_number);
        print_uart("\r\n");

        // Trigger high - signal glitcher to prepare
        DL_GPIO_setPins(GPIO_GRP_0_PORT, GPIO_GRP_0_TRIGGER_PIN_PIN);
        delay_cycles(TRIGGER_DELAY);

        // Start of vulnerable section
        print_uart("START\r\n");

        // Infinite loop that should never exit
        volatile uint32_t escape = 1;
        volatile uint32_t iteration = 0;
        while (escape) {
            iteration++;

            // Periodic heartbeat to detect lockups
            if (iteration % HEARTBEAT_INTERVAL == 0) {
                print_uart("HB:");
                print_uint32(iteration);
                print_uart("\r\n");
            }
        }

        // If we reach here, the glitch succeeded!
        print_uart("SUCCESS:ESCAPED_LOOP:");
        print_uint32(attempt_number);
        print_uart(":ITER:");
        print_uint32(iteration);
        print_uart("\r\n");

        // Trigger low - end of glitch window
        DL_GPIO_clearPins(GPIO_GRP_0_PORT, GPIO_GRP_0_TRIGGER_PIN_PIN);

        // Pause before next attempt
        print_uart("READY\r\n\r\n");
        delay_cycles(GLITCH_ATTEMPT_DELAY);

        attempt_number++;
    }
}