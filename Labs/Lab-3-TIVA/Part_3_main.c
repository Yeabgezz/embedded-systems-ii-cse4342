// Yeabsra Gebremeskel
// 

#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "clock.h"
#include "gpio.h"
#include "wait.h"

// Pins
#define RED_LED PORTF, 1
// PortF mask
#define RED_LED_MASK 2

// Initialize hardware function
void initHardware()
{
    initSystemClockTo40Mhz();                   // Initialize system clock to 40 MHz
    enablePort(PORTF);                          // Enable clocks for the PORTF
    selectPinPushPullOutput(RED_LED);           // Configure LED pin as a push-pull output
}

// Toggle the LED function using assembly code
void toggleBit()
{
    // Assembly code to toggle the requested bit of the port (inverting the LED)
    __asm("COUNT:       .field  0x400253FC");   // Define a memory location for the GPIO port
    __asm("WMS_LOOP0:   LDR R1, COUNT");        // Load the memory location into register R1
    __asm("             LDR R0, [R1]");         // Load the value at the memory location into register R0
    __asm("             EOR R0, R0, #2");       // XOR the value with 2 to toggle the LED bit
    __asm("             STR R0, [R1]");         // Store the modified value back to the memory location
    __asm("             B    WMS_LOOP0");       // Loop back to toggle the LED continuously
}

int main(void)
{
    initHardware();         // Initialize hardware
    while (true)            // Toggle the LED continuously
    {
        toggleBit();
    }
}
