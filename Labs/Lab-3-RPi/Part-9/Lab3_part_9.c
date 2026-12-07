{\rtf1\ansi\ansicpg1252\cocoartf2709
\cocoatextscaling0\cocoaplatform0{\fonttbl\f0\fswiss\fcharset0 Helvetica;}
{\colortbl;\red255\green255\blue255;}
{\*\expandedcolortbl;;}
\margl1440\margr1440\vieww11520\viewh8400\viewkind0
\pard\tx720\tx1440\tx2160\tx2880\tx3600\tx4320\tx5040\tx5760\tx6480\tx7200\tx7920\tx8640\pardirnatural\partightenfactor0

\f0\fs24 \cf0 //-----------------------------------------------------------------------------\
// Yeabsra Gebremeskel\
// \
// Lab 3 part 9\
//-----------------------------------------------------------------------------\
\
//\'97\'97\'97\'97\'97\'97\'97\'97\'98\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\'97\
// Hardware Target\
//-----------------------------------------------------------------------------\
\
// Target Platform: RPi 3b+\
// Target uC:       BCM2837\
// System Clock:    -\
\
// Hardware configuration:\
// Red LED:\
//   BCM27 drives the red LED through a 470 ohm current limiting resistor\
// Green LED:\
//   BCM22 drives the green LED through a 470 ohm current limiting resistor\
// Pushbutton:\
//   SW1 pulls BCM26 low, with external pull-up resistor\
\
//-----------------------------------------------------------------------------\
// Device includes, defines, and assembler directives\
//-----------------------------------------------------------------------------\
\
#include <stdlib.h>  // EXIT_ codes\
#include <stdio.h>   // printf\
#include <stdint.h>  // C99 integer types -- uint32_t\
#include <stdbool.h> // bool\
#include <fcntl.h>   // open\
#include <sys/mman.h> // mmap\
#include <unistd.h>  // close\
\
#define RED_LED_PIN 27\
\
//-----------------------------------------------------------------------------\
// GPIO Definitions and Macros\
//-----------------------------------------------------------------------------\
\
// Memory-mapped GPIO base address\
#define GPIO_BASE 0x3F200000\
\
// Offsets for GPIO registers\
#define GPFSEL0 0x00\
#define GPSET0  0x1C\
#define GPCLR0  0x28\
#define GPLEV0  0x34\
\
// Macros for GPIO access\
#define GPIO_REG(addr) (*(volatile uint32_t *)(gpio + (addr / sizeof(uint32_t))))\
\
//-----------------------------------------------------------------------------\
// Subroutines\
//-----------------------------------------------------------------------------\
\
volatile uint32_t *gpio;\
\
bool gpioOpen()\
\{\
    // Open /dev/gpiomem\
    int file = open("/dev/gpiomem", O_RDWR | O_SYNC);\
    bool success = (file >= 0);\
    if (success)\
    \{\
        // Map the GPIO memory\
        gpio = mmap(NULL, 0xB4, PROT_READ | PROT_WRITE, MAP_SHARED, file, 0);\
        success = (gpio != MAP_FAILED);\
        close(file);\
    \}\
    return success;\
\}\
\
void gpioSetMode(int pin, int mode)\
\{\
    int regOffset = pin / 10;\
    int bitOffset = (pin % 10) * 3;\
    uint32_t *reg = &GPIO_REG(GPFSEL0) + regOffset;\
    uint32_t mask = 0x7 << bitOffset;\
\
    // Set the GPIO pin's mode\
    *reg = (*reg & ~mask) | ((mode & 0x7) << bitOffset);\
\}\
\
void gpioWrite(int pin, int value)\
\{\
    // Set or clear the GPIO pin based on the 'value'\
    if (value)\
        GPIO_REG(GPSET0) = (1 << pin);\
    else\
        GPIO_REG(GPCLR0) = (1 << pin);\
\}\
\
int gpioRead(int pin)\
\{\
    // Read the GPIO pin's value\
    return (GPIO_REG(GPLEV0) >> pin) & 1;\
\}\
\
// Assembly function to toggle the red LED (BCM27)\
void toggleRedLed(void)\
\{\
    __asm("MOV R0, #27");    // Load the pin number (BCM27) into R0\
    __asm("BL gpioRead");    // Read the current LED state into R0\
    __asm("EOR R0, R0, #1"); // Toggle the LED state (1 becomes 0, and 0 becomes 1)\
    __asm("BL gpioWrite");   // Set the new LED state\
\}\
\
//-----------------------------------------------------------------------------\
// Main\
//-----------------------------------------------------------------------------\
\
int main(void)\
\{\
    if (!gpioOpen())\
        return EXIT_FAILURE;\
\
    gpioSetMode(RED_LED_PIN, 1); // Set BCM27 as an output\
    gpioWrite(RED_LED_PIN, 1);  // Turn on the red LED\
\
    while (true)\
    \{\
        toggleRedLed(); // Toggle the red LED using assembly\
    \}\
\
    return EXIT_SUCCESS;\
\}\
}