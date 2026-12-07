#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "clock.h"
#include "gpio.h"
#include "nvic.h"
#include "wait.h"

// Define pin for the red LED and push button
#define RED_LED_PIN     PORTF, 1
#define PUSH_BUTTON_PIN PORTF, 4

// Function prototypes
void initializeHardware();
void toggleRedLED();

//------------------------------------------------------------------------------------------
// Main function
int main(void)
{
    initializeHardware();               // Initialize hardware
    while(1);                           // Endless loop
}
//------------------------------------------------------------------------------------------
// Initialize hardware
void initializeHardware()
{
    initSystemClockTo40Mhz();               // Initialize system clock to 40 MHz
    enablePort(PORTF);                      // Enable clock for PORTF

   // Configure LED and push button pins
   selectPinPushPullOutput(RED_LED_PIN);
   setPinValue(RED_LED_PIN, 0);
   selectPinDigitalInput(PUSH_BUTTON_PIN);
   enablePinPullup(PUSH_BUTTON_PIN);
   disablePinInterrupt(PUSH_BUTTON_PIN);
   enablePinInterrupt(PUSH_BUTTON_PIN);
   enableNvicInterrupt(46);
   selectPinInterruptFallingEdge(PUSH_BUTTON_PIN);
}
//------------------------------------------------------------------------------------------
// Toggle the red LED
void toggleRedLED()
{
    setPinValue(RED_LED_PIN, 1);
    clearPinInterrupt(RED_LED_PIN);
}
//------------------------------------------------------------------------------------------
