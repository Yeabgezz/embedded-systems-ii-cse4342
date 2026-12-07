{\rtf1\ansi\ansicpg1252\cocoartf2709
\cocoatextscaling0\cocoaplatform0{\fonttbl\f0\fswiss\fcharset0 Helvetica;}
{\colortbl;\red255\green255\blue255;}
{\*\expandedcolortbl;;}
\margl1440\margr1440\vieww11520\viewh8400\viewkind0
\pard\tx720\tx1440\tx2160\tx2880\tx3600\tx4320\tx5040\tx5760\tx6480\tx7200\tx7920\tx8640\pardirnatural\partightenfactor0

\f0\fs24 \cf0 // Yeabsra Gebremeskel\
// Student ID: \
// Lab 3 Part 11\
\
//-----------------------------------------------------------------------------\
// Hardware Target\
//-----------------------------------------------------------------------------\
\
// Target Platform: EK-TM4C123GXL Evaluation Board\
// Target Microcontroller: TM4C123GH6PM\
// System Clock: 40 MHz\
\
// Hardware configuration:\
// Blue LED:\
//   PA2 drives an NPN transistor that powers the blue LED\
// Pushbutton:\
//   PA3 pulls pin PA4 low (internal pull-up is used)\
\
//-----------------------------------------------------------------------------\
// Device includes, defines, and assembler directives\
//-----------------------------------------------------------------------------\
\
#include <stdint.h>\
#include <stdbool.h>\
#include "tm4c123gh6pm.h"\
#include "clock.h"\
#include "gpio.h"\
#include "nvic.h"\
#include "wait.h"\
\
// Define pins and their associated port (Port A)\
#define BLUE_LED_PIN    PA2\
#define PUSH_BUTTON_PIN PA3\
\
//-----------------------------------------------------------------------------\
// Subroutines\
//-----------------------------------------------------------------------------\
\
// Function to handle the falling-edge interrupt and set the LED\
void handleInterrupt()\
\{\
    // Set the blue LED pin high\
    setPinValue(BLUE_LED_PIN, 1);\
    \
    // Clear the interrupt flag for the blue LED pin\
    clearPinInterrupt(BLUE_LED_PIN);\
\}\
\
// Initialize Hardware\
void initializeHardware()\
\{\
    // Initialize the system clock to 40 MHz\
    initSystemClockTo40MHz();\
\
    // Enable the clock for Port A\
    enablePort(PORTA);\
\
    // Configure the blue LED pin as a push-pull output and turn it off\
    selectPinPushPullOutput(BLUE_LED_PIN);\
    setPinValue(BLUE_LED_PIN, 0);\
\
    // Configure the push button pin as a digital input with pull-up enabled\
    selectPinDigitalInput(PUSH_BUTTON_PIN);\
    enablePinPullup(PUSH_BUTTON_PIN);\
\
    // Disable any previous pin interrupt configuration for the push button\
    disablePinInterrupt(PUSH_BUTTON_PIN);\
\
    // Configure the push button to trigger on a falling edge\
    selectPinInterruptFallingEdge(PUSH_BUTTON_PIN);\
\
    // Enable the pin interrupt for the push button\
    enablePinInterrupt(PUSH_BUTTON_PIN);\
\
    // Enable the NVIC interrupt for Port A (where both pins are)\
    enableNvicInterrupt(INT_GPIOA);\
\}\
\
//-----------------------------------------------------------------------------\
// Main\
//-----------------------------------------------------------------------------\
\
int main(void)\
\{\
    // Initialize hardware\
    initializeHardware();\
\
    while (true)\
    \{\
        // Main loop - nothing to do here since we're using interrupts\
    \}\
\}\
}