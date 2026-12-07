// UART0 Library
// Jason Losh

//-----------------------------------------------------------------------------
// Hardware Target
//-----------------------------------------------------------------------------

// Target Platform: EK-TM4C123GXL
// Target uC:       TM4C123GH6PM
// System Clock:    -

// Hardware configuration:
// UART Interface:
//   U0TX (PA1) and U0RX (PA0) are connected to the 2nd controller
//   The USB on the 2nd controller enumerates to an ICDI interface and a virtual COM port

//-----------------------------------------------------------------------------
// Device includes, defines, and assembler directives
//-----------------------------------------------------------------------------

#include <inttypes.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <String.h>
#include "tm4c123gh6pm.h"
#include "uart0.h"
#include "gpio.h"

// Pins
#define UART_TX PORTA,1
#define UART_RX PORTA,0

//-----------------------------------------------------------------------------
// Global variables
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Subroutines
//-----------------------------------------------------------------------------

// Initialize UART0
void initUart0(void)
{
    // Enable clocks
    SYSCTL_RCGCUART_R |= SYSCTL_RCGCUART_R0;
    _delay_cycles(3);
    enablePort(PORTA);

    // Configure UART0 pins
    selectPinPushPullOutput(UART_TX);
    selectPinDigitalInput(UART_RX);
    setPinAuxFunction(UART_TX, GPIO_PCTL_PA1_U0TX);
    setPinAuxFunction(UART_RX, GPIO_PCTL_PA0_U0RX);

    // Configure UART0 with default baud rate
    UART0_CTL_R = 0;                                    // turn-off UART0 to allow safe programming
    UART0_CC_R = UART_CC_CS_SYSCLK;                     // use system clock (usually 40 MHz)
}

// Set baud rate as function of instruction cycle frequency
void setUart0BaudRate(uint32_t baudRate, uint32_t fcyc)
{
    uint32_t divisorTimes128 = (fcyc * 8) / baudRate;   // calculate divisor (r) in units of 1/128,
                                                        // where r = fcyc / 16 * baudRate
    divisorTimes128 += 1;                               // add 1/128 to allow rounding
    UART0_CTL_R = 0;                                    // turn-off UART0 to allow safe programming
    UART0_IBRD_R = divisorTimes128 >> 7;                // set integer value to floor(r)
    UART0_FBRD_R = ((divisorTimes128) >> 1) & 63;       // set fractional value to round(fract(r)*64)
    UART0_LCRH_R = UART_LCRH_WLEN_8 | UART_LCRH_FEN;    // configure for 8N1 w/ 16-level FIFO
    UART0_CTL_R = UART_CTL_TXE | UART_CTL_RXE | UART_CTL_UARTEN;
                                                        // turn-on UART0
}

// Blocking function that writes a serial character when the UART buffer is not full
void putcUart0(char c)
{
    while (UART0_FR_R & UART_FR_TXFF);               // wait if uart0 tx fifo full
    UART0_DR_R = c;                                  // write character to fifo
}

// Blocking function that writes a string when the UART buffer is not full
void putsUart0(char* str)
{
    uint8_t i = 0;
    while (str[i] != '\0')
        putcUart0(str[i++]);
}

// Blocking function that returns with serial data once the buffer is not empty
char getcUart0(void)
{
    while (UART0_FR_R & UART_FR_RXFE);               // wait if uart0 rx fifo empty
    return UART0_DR_R & 0xFF;                        // get character from fifo
}

// Returns the status of the receive buffer
bool kbhitUart0(void)
{
    return !(UART0_FR_R & UART_FR_RXFE);
}


//-----------------------------------------------------------------------------
// UART
//-----------------------------------------------------------------------------
char getsUart0(USER_DATA* data)
{
      uint32_t count = 0;
      char c;
      while (true)
      {
            c = getcUart0();
            if (c == 8 || c == 127)
            {
                  if (count > 0)
                  {
                      count--;
                  }
            }
            else if (c == 13)
            {
                  data->buffer[count] = '\0';
                  return 0;
            }
            else if (c >= 32 && c <= 126)
            {
                  if (count < MAX_CHARS)
                  {
                    data->buffer[count] = c;
                    count++;
                  }
                  else
                  {
                    data->buffer[count] = '\0';
                    return 0;
                  }
            }
      }
}

void parseFields(USER_DATA* data)
{
  char prevCharType = 'd';
  int i = 0;
  data->fieldCount = 0;
  while(data->buffer[i] != '\0')
  {
    char c = data->buffer[i];
    char curCharType;
    if(isalpha(c)) {
      curCharType = 'a';
    }
    else if(isdigit(c) || c == '-' || c == '.')
    {
      curCharType = 'n' ;
    }
    else {
      curCharType = 'd';
      data->buffer[i] = '\0';
    }

    if(prevCharType == 'd' && curCharType != 'd')
    {
       data->fieldType[data->fieldCount] = curCharType;
       data->fieldPosition[data->fieldCount] = i;
       data->fieldCount++;

       if(data->fieldCount == MAX_FIELDS)
       {
         break;
       }
    }
    prevCharType = curCharType;
    i++;
  }


}

char* getFieldString(USER_DATA* data, uint8_t fieldNumber)
{
    if(fieldNumber < data->fieldCount && data->fieldType[fieldNumber] == 'a')
    {
        // field is in range
        return &data->buffer[data->fieldPosition[fieldNumber]];
    }
    else
    {
        // field out of range
        return NULL;
    }
}


int32_t getFieldInteger(USER_DATA* data, uint8_t fieldNumber)
{
    int32_t value = 0;
    int i = 0;


    if (fieldNumber < data->fieldCount && data->fieldType[fieldNumber] == 'n')
    {
        char *str = &(data->buffer[data->fieldPosition[fieldNumber]]);

        while (str[i] >= '0' && str[i] <= '9')
        {
            value = value * 10 + (str[i] - '0');
            i++;
        }

        return value;
    }

    return 0;
}

bool isCommand(USER_DATA* data, const char strCommand[], uint8_t minArguments)
{
    // Get command string
    char* command = getFieldString(data, 0);
    // Compare command string
    if(strcmp(command, strCommand) == 0)
    {
      // Check number of arguments
      if(((data->fieldCount) - 1) >= minArguments)
      {
        return true;
      }
    }
    return false;
}

