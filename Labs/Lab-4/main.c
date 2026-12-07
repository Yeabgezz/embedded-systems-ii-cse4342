//-----------------------------------------------------------------------------
// Lab 4: Hibernation Mode
// Authors: Yeabsra Gebremeskel
//-----------------------------------------------------------------------------

#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "clock.h"
#include "gpio.h"
#include "nvic.h"
#include "wait.h"

// Pin Definitions
#define RED_LED   PORTF,1
#define BLUE_LED  PORTF,2
#define GREEN_LED PORTF,3
#define SW1       PORTF,0
#define SW2       PORTF,4

//-----------------------------------------------------------------------------
// Function Prototypes
//-----------------------------------------------------------------------------
void waitForHibernationMode();
void waitForHibernationCompletion();
void enable32kHzOscillator();
void configureHibernationSettings();
void initHibernationMode();
void initHardware();

//-----------------------------------------------------------------------------
// Wait for Hibernation Mode
//-----------------------------------------------------------------------------
void waitForHibernationMode()
{
    // Block until SW2 is pressed
    while (getPinValue(SW2));
}

//-----------------------------------------------------------------------------
// Wait for Hibernation Module to Complete
//-----------------------------------------------------------------------------
void waitForHibernationCompletion()
{
    while ((HIB_CTL_R & HIB_CTL_WRC) == 0);
}

//-----------------------------------------------------------------------------
// Enable 32kHz Oscillator
//-----------------------------------------------------------------------------
void enable32kHzOscillator()
{
    while ((HIB_CTL_R & HIB_CTL_WRC) == 0);
    waitForHibernationCompletion();

    HIB_IM_R |= HIB_IM_WC;
    waitForHibernationCompletion();

    HIB_CTL_R |= HIB_CTL_CLK32EN;
    waitForHibernationCompletion();

    while ((HIB_MIS_R & HIB_MIS_WC) == 0);
    waitForHibernationCompletion();
}
//-----------------------------------------------------------------------------
// Configure Hibernation Settings
//-----------------------------------------------------------------------------
void configureHibernationSettings()
{
    waitForHibernationCompletion();

    // Enable clock for Port F
    SYSCTL_SCGCGPIO_R |= SYSCTL_SCGCGPIO_S5;
    waitForHibernationCompletion();

    // Disable previous interrupts
    HIB_IM_R &= ~(HIB_IM_RTCALT0 | HIB_IM_EXTW);
    waitForHibernationCompletion();

    // Enable hibernation module features
    HIB_CTL_R |= HIB_CTL_VDD3ON | HIB_CTL_RTCEN | HIB_CTL_RTCWEN | HIB_CTL_PINWEN;
    waitForHibernationCompletion();

    // Set a 5-second match value for the RTC
    HIB_RTCM0_R = 5;
    waitForHibernationCompletion();

    // Clear sub-second and load values
    HIB_RTCSS_R = 0;
    waitForHibernationCompletion();

    HIB_RTCLD_R = 0;
    waitForHibernationCompletion();

    // Clear potential interrupt flags
    HIB_IC_R |= HIB_IC_RTCALT0 | HIB_IC_EXTW;
    waitForHibernationCompletion();
}

//-----------------------------------------------------------------------------
// Initialize Hibernation Mode
//-----------------------------------------------------------------------------
void initHibernationMode()
{
    SYSCTL_RCGCHIB_R |= SYSCTL_RCGCHIB_R0;
    _delay_cycles(3);

    if (HIB_CTL_R & HIB_CTL_CLK32EN)
    {
        configureHiberationSetings();
    }
    else
    {
        enable32kHzOscillator();
    }

    // LEDs are off
    setPinValue(RED_LED, 0);
    setPinValue(GREEN_LED, 0);
    setPinValue(BLUE_LED, 0);

    // Request to enter hibernation mode
    HIB_CTL_R |= HIB_CTL_HIBREQ;
}

//-----------------------------------------------------------------------------
// Initialize Hardware
//-----------------------------------------------------------------------------
void initHardware()
{
    // Initialize system clock to 40 MHz
    initSystemClockTo40Mhz();

    // Enable clocks
    enablePort(PORTF);

    // Configure LED and pushbutton pins
    selectPinDigitalInput(SW2);
    enablePinPullup(SW2);
    selectPinPushPullOutput(GREEN_LED);
    selectPinPushPullOutput(BLUE_LED);
    selectPinPushPullOutput(RED_LED);
}

//-----------------------------------------------------------------------------
// Main Function
//-----------------------------------------------------------------------------
int main()
{
    initHardware();
    SYSCTL_SCGCGPIO_R |= SYSCTL_SCGCGPIO_S5;


    if (HIB_RIS_R & HIB_RIS_RTCALT0)
    {
        setPinValue(BLUE_LED, 0);
        setPinValue(GREEN_LED, 0);
        setPinValue(RED_LED, 1);
        waitMicrosecond(1000000);
    }

    if (HIB_RIS_R & HIB_RIS_EXTW)
    {
        setPinValue(RED_LED, 0);
        setPinValue(GREEN_LED, 0);
        setPinValue(BLUE_LED, 1);
        waitMicrosecond(1000000);
    }

    setPinValue(RED_LED, 0);
    setPinValue(BLUE_LED, 0) ;
    setPinValue(GREEN_LED, 1);


    while (true)
    {
        waitForHibernationMode();
        initHibernationMode();
    }
    //HIB_IC_R |= HIB_IC_RTCALT0 | HIB_IC_EXTW;
    waitForHibernationCompletion();
}
