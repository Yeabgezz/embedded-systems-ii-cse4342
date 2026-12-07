// Yeabsra Gebremeskel
// Lab 1 - SPI Bus Expander

//-----------------------------------------------------------------------------
// Hardware Configuration
//-----------------------------------------------------------------------------

// Target Platform: EK-TM4C123GXL
// Microcontroller: TM4C123GH6PM
// System Clock: Not specified

// Hardware Configuration:
// This code interfaces with a SPI (Serial Peripheral Interface) bus expander using the following pins:
//   - MOSI (Master Out Slave In) on PA5 (SSI0Tx)
//   - MISO (Master In Slave Out) on PA4 (SSI0Rx)
//   - Chip Select (~CS) on PA3 (SSI0Fss)
//   - Serial Clock (SCLK) on PA2 (SSI0Clk)
//   - A push button on PA6 is used as an interrupt source.

//-----------------------------------------------------------------------------
// Headers and Libraries
//-----------------------------------------------------------------------------
#include <stdint.h>
#include <stdbool.h>
#include "tm4c123gh6pm.h"
#include "spi0.h"
#include "gpio.h"
#include "wait.h"
#include "nvic.h"

//Functions
void initHw();
void pushButtonIsr();
void spiWriteTransaction(uint8_t address, uint8_t data);
uint8_t spiReadTransaction(uint8_t address);


// Define pins used in the hardware configuration
#define SSI0TX   PORTA,5     // MOSI (Master Out Slave In) pin
#define SSI0RX   PORTA,4     // MISO (Master In Slave Out) pin
#define SSI0FSS  PORTA,3     // Chip Select (CS) pin
#define SSI0CLK  PORTA,2     // Serial Clock (SCLK) pin

#define SPI_INT  PORTA,6     // Push button pin used for interrupt

// Main Function
int main(void)
{
    // Initialize hardware
    initHw();

    uint8_t retval = 0;

    setPinValue(SSI0FSS, 1);               // Set chip select high
    spiWriteTransaction(0x00, 0x80);       // Configure the push button as an input
    spiWriteTransaction(0x06, 0x80);       // Enable pull-up for the push button

    spiWriteTransaction(0x09, 0x20);       // Turn green LED on
    waitMicrosecond(100000);               // Wait for a specified duration (1 second)
    spiWriteTransaction(0x09, 0x04);       // Turn red LED on

    // Waiting for the push button press and toggling LEDs
    while (retval != 0x04)
    {
        retval = spiReadTransaction(0x09);
    }

    // Implementation after push button pressed
    spiWriteTransaction(0x09, 0x20);   // Turn the green LED on
    waitMicrosecond(1000000);          // Wait for a specified duration (1 second)
    spiWriteTransaction(0x09, 0x04);   // Turn the red LED on

    spiWriteTransaction(0x02, 0x80);   // Configure GPINTEN (GPIO Interrupt Enable) for the push button
    spiWriteTransaction(0x03, 0x80);   // Configure DEFVAL (Default Compare Value) for the push button
    spiWriteTransaction(0x04, 0x80);   // Configure INTCON (Interrupt Control) for the push button
    spiWriteTransaction(0x05, 0x02);   // Configure IOCON (I/O Configuration) for the push button - open drain

    spiReadTransaction(0x09);          // Do a read for GPIO

    selectPinDigitalInput(SPI_INT);
    selectPinInterruptRisingEdge(PORTA, 6);
    clearPinInterrupt(SPI_INT);
    enablePinInterrupt(SPI_INT);

    // Clear any pending GPIOA interrupt and enable the NVIC interrupt for GPIOA
    enableNvicInterrupt(INT_GPIOA);
    while (true);
}

// Initialize Hardware
void initHw()
{
    initSpi0(USE_SSI_RX);
    setSpi0BaudRate(2e6, 40e6);
    setSpi0Mode(1, 1);
    selectPinPushPullOutput(SSI0FSS);
    selectPinDigitalInput(SPI_INT);
    enablePinPullup(SPI_INT);
}

// Interrupt Service Routine for the push button
void pushButtonIsr()
{
    spiWriteTransaction(0x09, 0x20);        // Turn on the green LED by sending SPI commands to the bus expander
    spiReadTransaction(0x08);               // Clear the interrupt by reading from the bus expander's register
    clearPinInterrupt(SPI_INT);             // Clear the GPIO interrupt flag
}

// Function to perform SPI transaction
void spiWriteTransaction(uint8_t address, uint8_t data)
{
    setPinValue(SSI0FSS, 0);        // Set chip select low
    writeSpi0Data(0x40);            // Send command
    readSpi0Data();                 // Dummy read
    writeSpi0Data(address);         // Send address
    readSpi0Data();                 // Dummy read
    writeSpi0Data(data);            // Send data
    readSpi0Data();                 // Dummy read
    setPinValue(SSI0FSS, 1);        // Set chip select high to end the transaction
}

uint8_t spiReadTransaction(uint8_t address)
{
    uint8_t retval;

    setPinValue(SSI0FSS, 0);        // Set chip select low
    writeSpi0Data(0x41);            // Send command
    readSpi0Data();                 // Dummy read
    writeSpi0Data(address);         // Send address
    readSpi0Data();                 // Read
    writeSpi0Data(0x00);            // Dummy data
    retval = readSpi0Data();        // Read the result
    setPinValue(SSI0FSS, 1);        // Set chip select high to end the transaction

    return retval;
}
