// Yeabsra Gebremeskel
// 

#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "clock.h"
#include "gpio.h"
#include "wait.h"

//-----------------------------------------------------------------------------
// Initialize Hardware
//-----------------------------------------------------------------------------

// Pins and Masks
#define BLUE_LED_PIN PORTF, 2
#define BLUE_LED_MASK 4     //2^2

#define BLUE_LED      (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 2*4)))


void initHw()
{
    initSystemClockTo40Mhz();                       // Initialize system clock to 40 MHz
    enablePort(PORTF);                              // Enable clock
    selectPinPushPullOutput(BLUE_LED_PIN);          // Configure LED
}

void toggleBit()
{
    while (true)
    {
        BLUE_LED ^= 1;
    }
}

//-----------------------------------------------------------------------------
// Main
//-----------------------------------------------------------------------------

int main(void)
{
    initHw();               // Initialize hardware
    toggleBit();            // Toggle the requested bit of the port
}
