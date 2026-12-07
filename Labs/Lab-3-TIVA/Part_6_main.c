// Yeabsra Gebremeskel
// 

#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "clock.h"
#include "gpio.h"
#include "wait.h"

// Define the blue LED pin  and Mask
#define BLUE_LED_PIN    PORTF, 2
#define BLUE_LED_MASK   (1 << 2)  // Bit 2

// Function prototypes
void initializeHardware();
void toggleBlueLED();
//-----------------------------------------------------------------------------------------------------------------------
// Main function
int main(void)
{
    initializeHardware();           // Initialize hardware
    while (true)                    // Toggle the blue LED
    {
        toggleBlueLED();
    }
}
//-----------------------------------------------------------------------------------------------------------------------
// Function to initialize hardware
void initializeHardware()
{
    initSystemClockTo40Mhz();                                       // Initialize system clock to 40 MHz
    enablePort(PORTF);                                              // Enable clocks
    selectPinPushPullOutput(BLUE_LED_PIN);
}
//-----------------------------------------------------------------------------------------------------------------------
// Function to toggle the blue LED using assembly code
void toggleBlueLED()
{
    __asm("COUNT:       .field  0x400253FC");
    __asm("WMS_LOOP0:   LDR R1, COUNT");
    __asm("             LDR R0, [R1]");
    __asm("             EOR R0, R0, #4");
    __asm("             STR R0, [R1]");
    __asm("             B    WMS_LOOP0");
}
