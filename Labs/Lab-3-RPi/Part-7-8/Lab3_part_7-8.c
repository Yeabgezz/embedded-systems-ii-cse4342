//Yeabsra Gebremeskel
//
//Lab 7 -8 

//-----------------------------------------------------------------------------
// Hardware Target
//-----------------------------------------------------------------------------

// Target Platform: Raspberry Pi 3B+
// Target MCU: BCM2837
// System Clock: N/A

// Hardware configuration:
// Red LED:
//   BCM27 drives the red LED through a 470 ohm current limiting resistor
// Green LED:
//   BCM22 drives the green LED through a 470 ohm current limiting resistor
// Pushbutton:
//   SW1 pulls BCM26 low, with an external pull-up resistor

//-----------------------------------------------------------------------------
// Device includes, defines, and assembler directives
//-----------------------------------------------------------------------------

#include <stdio.h>     // Standard Input/Output
#include <stdint.h>    // Standard integer types
#include <stdbool.h>   // Standard boolean type
#include <fcntl.h>     // File control options
#include <sys/mman.h>  // Memory management
#include <unistd.h>    // POSIX OS API
#include <stdlib.h>    // Standard library functions

#define RED_LED_PIN 27

//-----------------------------------------------------------------------------
// GPIO Handling Functions
//-----------------------------------------------------------------------------

volatile uint32_t *gpio;

bool openGpioMemory()
{
    // Open /dev/gpiomem 
    // Use instead of /dev/mem since location does not change and no root access required
    int gpioMemoryFile = open("/dev/gpiomem", O_RDWR | O_SYNC);
    bool success = (gpioMemoryFile >= 0);
    if (success)
    {
        // Create a memory map to the physical memory location of /dev/gpiomem with an aperture size of 0xB4
        // Memory should be read/write and shared
        gpio = mmap(NULL, 0xB4, PROT_READ | PROT_WRITE, MAP_SHARED, gpioMemoryFile, 0);
        success = (gpio != MAP_FAILED);

        // Close /dev/gpiomem 
        close(gpioMemoryFile);
    }
    return success;
}

void setGpioMode(int pin, int mode)
{
    uint32_t registerOffset = pin / 10;
    uint32_t bitOffset = (pin % 10) * 3;

    // Set the GPIO pin mode
    gpio[registerOffset] &= ~(7 << bitOffset);
    gpio[registerOffset] |= (mode << bitOffset);
}

void writeGpioPin(int pin, int value)
{
    if (value)
        gpio[pin / 32 + 7] = (1 << (pin % 32));
    else
        gpio[pin / 32 + 10] = (1 << (pin % 32));
}

int readGpioPin(int pin)
{
    return (gpio[pin / 32 + 13] >> (pin % 32)) & 1;
}

void toggleGpioPin(int pin)
{
    writeGpioPin(pin, !readGpioPin(pin));
}

//-----------------------------------------------------------------------------
// Main
//-----------------------------------------------------------------------------

int main(void)
{
    if (!openGpioMemory())
        return EXIT_FAILURE;

    setGpioMode(RED_LED_PIN, 1); // Set RED_LED_PIN as an output
    writeGpioPin(RED_LED_PIN, 1); // Turn on RED_LED_PIN

    while (true)
    {
        toggleGpioPin(RED_LED_PIN);
    }
}
