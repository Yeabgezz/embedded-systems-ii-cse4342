#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "clock.h"
#include "gpio.h"
#include "wait.h"

// Define the red LED pin
#define RED_LED_PIN     PORTF, 1

// Mask for the red LED pin
#define RED_LED_MASK  2  // Bit 1

// Function to initialize hardware
void initializeHardware()
{
    initSystemClockTo40Mhz();                  // Initialize system clock to 40 MHz
    enablePort(PORTF);                         // Enable clock for PORTF
    selectPinPushPullOutput(RED_LED_PIN);              // Configure the red LED pin as a push-pull output
}

// Function to toggle the red LED
void toggleRedLED()
{
    while (true)
    {
        uint32_t portfValue = GPIO_PORTF_DATA_R;     // Read the current value of PORTF
        portfValue ^= RED_LED_MASK;                     // Toggle the red LED bit
        GPIO_PORTF_DATA_R = portfValue ;              // Write the new value back to PORTF to toggle the LED
        waitMicrosecond(500);                           // Delay for a short period to control LED blinking speed
    }
}

// Main function
int main(void)
{
    initializeHardware();               // Initialize hardware
    toggleRedLED();                     // Toggle the red LED
    return 0;
}
