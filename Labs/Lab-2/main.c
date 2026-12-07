// Yeabsra Gebremeskel
// Lab 2 - I2C

//-----------------------------------------------------------------------------
// Hardware Target
//-----------------------------------------------------------------------------

// Target Platform: EK-TM4C123GXL
// Target uC:       TM4C123GH6PM
// System Clock:    -

// Hardware configuration:
//   i2c0 Interface:
//   SDA on PB2 (SSI0Tx)
//   SCL on PB3 (SSI0Clk)
//   A2 to ground (SSI0Rx)
//   Hook in PushButtonIsr to GPIOA IVT entries PB6
//-----------------------------------------------------------------------------
// Device includes, defines, and assembler directives
//-----------------------------------------------------------------------------

#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "i2c0.h"
#include "gpio.h"
#include "wait.h"
#include "nvic.h"
#include "clock.h"

// REGISTER ADDRESS for MCP23008 (I2C Expander)
#define IODIR   0x00   // I/O Direction Register
#define GPINTEN 0x02   // GPIO Interrupt Enable Register
#define DEFVAL  0x03   // Default Compare Register
#define INTCON  0x04   // Interrupt Control Register
#define IOCON   0x05   // I/O Expander Configuration Register
#define GPPU    0x06   // GPIO Pull-Up Register
#define INTCAP  0x08   // Interrupt Capture Register
#define GPIO    0x09   // GPIO Port Register

#define INTPOL  0x02


// Define the pins you are using for I2C communication and interrupt
#define I2C0_SCL PORTB, 2
#define I2C0_SDA PORTB, 3
#define I2C0_INT PORTA, 6

// Define constants for readability
#define Write   0x23   // I2C Write Address for MCP23008
#define Read    0x23   // I2C Read Address for MCP23008

// Define GPIO pins for Red LED, Green LED, and Pushbutton
#define RedPin          0x04        // GP2 on the MCP23008
#define GreenPin        0x20        // GP5 on the MCP23008
#define PushButtonPin   0x80        // GP7 on the MCP23008

// Function Prototypes
void initHw();
void pushButtonIsr();

int main(void)
{
    initHw();// Initialize hardware
    uint8_t retval = 0; // Variable to store the MCP23008 GPIO state

    writeI2c0Register(Write, IODIR, PushButtonPin);  // Configure pushbutton as input in IODIR register
    writeI2c0Register(Write, GPPU, PushButtonPin);   // Enable pull-up for the pushbutton

    writeI2c0Register(Write, GPIO, GreenPin);   // Turn on the green LED
    waitMicrosecond(1000000);                   // Wait for a specified duration
    writeI2c0Register(Write, GPIO, RedPin);          // Turn on the red LED

    // Wait for the pushbutton to be pressed (assumes pushbutton generates 0x04 when pressed)
    while (retval != RedPin)
    {
        retval = readI2c0Register(Read, GPIO);
    }

    writeI2c0Register(Write, GPIO, GreenPin);   // Turn on the green LED
    waitMicrosecond(1000000);                   // Wait for a specified duration
    writeI2c0Register(Write, GPIO, RedPin);     // Turn on the red LED

    // Configure GPIO interrupts on the pushbutton pin
    writeI2c0Register(Write, GPINTEN,PushButtonPin);     // Enable interrupts on the pushbutton pin
    writeI2c0Register(Write, DEFVAL, PushButtonPin);     // Set default value to trigger interrupt
    writeI2c0Register(Write, INTCON, PushButtonPin);     // Configure interrupt on change
    writeI2c0Register(Write, IOCON,  INTPOL);            // Configure IOCON for correct behavior

    readI2c0Register(Read, GPIO);                    // Clear any existing interrupts from the MCP23008

    // Configure GPIO interrupt for I2C0_INT pin
    selectPinDigitalInput(I2C0_INT);
    selectPinInterruptRisingEdge(PORTA, 6);     // Trigger on rising edge of the interrupt pin
    clearPinInterrupt(I2C0_INT);                // Clear any pending interrupt
    enablePinInterrupt(I2C0_INT);               // Enable the interrupt

    // Clear any pending GPIOA interrupt and enable the NVIC interrupt for GPIOA
    enableNvicInterrupt(INT_GPIOA);             // Enable the NVIC interrupt for GPIOB

    while (true);
}

// Initialize hardware
void initHw()
{
    initSystemClockTo40Mhz();           // Initialize system clock to 40 MHz
    initI2c0();                         // Initialize I2C communication
    enablePort(PORTA);                  // Enable PortB (the GPIO port where I2C and interrupts are configured)
    selectPinDigitalInput(I2C0_INT);    // Configure I2CINT pin as a digital input
    enablePinPullup(I2C0_INT);          // Enable pull-up for the I2CINT pin
}

// GPIO Interrupt Service Routine (ISR) for pushbutton
void pushButtonIsr()
{
    writeI2c0Register(Write, GPIO, GreenPin);   // Turn on the green LED
    readI2c0Register(Read, INTCAP);             // Clear any existing interrupts from the MCP23008
    clearPinInterrupt(I2C0_INT);                // Clear any pending interrupt

}
