 #include <inttypes.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "clock.h"
#include "wait.h"
#include "uart0.h"
#include "adc0.h"
#include "gpio.h"
#include "nvic.h"
#include "tm4c123gh6pm.h"

// Define constants for LEDs
#define RED_LED    (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 1*4)))
#define GREEN_LED   (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 3*4)))
#define BLUE_LED    (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 2*4)))

// Define masks for LEDs
#define BLUE_LED_MASK 4
#define GREEN_LED_MASK 8
#define RED_LED_MASK 2

// Define masks for microphones and ADC channels
#define AIN7_MASK 1
#define AIN6_MASK 2
#define AIN5_MASK 4
#define AIN4_MASK 8
#define AIN7 PORTD,0
#define AIN6 PORTD,1
#define AIN5 PORTD,2
#define AIN4 PORTD,3

#define MAX_CHARS 80
#define MAX_FIELDS 5
#define SPEED_OF_SOUND 345
#define SENSITIVITY 94
#define NUM_MIC 4
#define MAX_EVENTS 10

// UserData structure to hold user input data
typedef struct UserData
{
    char buffer[MAX_CHARS+1];
    uint8_t fieldCount;
    uint8_t fieldPosition[MAX_FIELDS];
    char fieldType[MAX_FIELDS];
} UserData;

void initHw();
void dataIsr();
void calculateTdoa();
char getUserInput(UserData* data);
void parseFields(UserData* data);
char* getFieldString(UserData* data, uint8_t fieldNumber);
int32_t getFieldInteger(UserData* data, uint8_t fieldNumber);
bool isCommand(UserData* data, const char strCommand[], uint8_t minArguments);
int myStrCmp(char *s1, char *s2);

int main(void)
{
    UserData data;

    // Initialize hardware and UART
    initHw();
    initUart0();
    initAdc0Ss0();

    setUart0BaudRate(115200, 40e6);

    setAdc0Ss0Mux(7);
    setAdc0Ss0Mux(6);
    setAdc0Ss0Mux(5);
    setAdc0Ss0Mux(4);
    setAdc0Ss0Log2AverageCount(2);

    enableNvicInterrupt(INT_ADC0SS0);

    while (true)
    {
        bool valid= false;

        getUserInput(&data);
        parseFields(&data);

        // Check if the command is "reset"
        if(isCommand(&data,"reset",0))
        {
            valid = true;
            // Reset the hardware
            putsUart0("\nThe Hardware shall be reset\n");
            SYSCTL_RESC_R |= SYSCTL_RESC_POR | SYSCTL_RESC_EXT ;
            RED_LED =1;
        }

        // Check if the command is "average"
        else if(isCommand(&data, "average",0))
        {
            valid = true;
            // Display average values of microphones
            snprintf(data.buffer, sizeof(data.buffer),"\nAverage Value of Microphone[1]:  %7"PRIu32" DAC units \t | %f Sound Pressure Level(SPL)\n", mic1DacValue,mic1SplValue);
            putsUart0(data.buffer);
            waitMicrosecond(1000000);
            snprintf(data.buffer, sizeof(data.buffer),"\nAverage Value of Microphone[2]:  %7"PRIu32" DAC units \t | %f Sound Pressure Level(SPL)\n", mic2DacValue,mic2SplValue);
            putsUart0(data.buffer);
            waitMicrosecond(1000000);
            snprintf(data.buffer, sizeof(data.buffer),"\nAverage Value of Microphone[3]:  %7"PRIu32" DAC units \t | %f Sound Pressure Level(SPL)\n", mic3DacValue,mic3SplValue);
            putsUart0(data.buffer);
            waitMicrosecond(1000000);
            snprintf(data.buffer, sizeof(data.buffer),"\nAverage Value of Microphone[4]:  %7"PRIu32" DAC units \t | %f Sound Pressure Level(SPL)\n", mic4DacValue,mic4SplValue);
            putsUart0(data.buffer);
            waitMicrosecond(1000000);
        }

        // Check if the command is "tdoa"
        else if(isCommand(&data, "tdoa",1))
        {
            valid = true;
            // Enable TDoA and set threshold values
            tdoaEnabled = true;
            mic1Threshold = getFieldInteger(&data,1);
            mic2Threshold = getFieldInteger(&data,2);
            mic3Threshold = getFieldInteger(&data,3);
            mic4Threshold = getFieldInteger(&data,4);
            holdoffTime = getFieldInteger(&data,5);
            backoffTime = getFieldInteger(&data,6);
            hysteresis = getFieldInteger(&data,7);
        }

        // Check if the command is "fail"
        else if(isCommand(&data, "fail",0))
        {
            valid = true;
            // Enable fail
            failEnabled = true;
        }

        // If command is not recognized, display error message
        if(!valid)
        {
            putsUart0("\nInvalid Command. Please enter a valid command\n");
        }
    }

    return 0;
}

void parseFields(UserData* data)
{
    int i =0;
    int k = 0;
    data->fieldCount = 0;
    bool delimiter = false;

    // Parse the user input and determine the field type and position
    while(data->buffer[i]!='\0')
    {
        if(data->buffer[i]>=65 && data->buffer[i]<=90 || data->buffer[i]>=97 && data->buffer[i]<=122)
        {
            if(delimiter == false)
            {
                data->fieldType[k] = 'a';
                data->fieldPosition[k] = i;
                data->fieldCount++;
                k++;
                delimiter = true;
            }
        }

        else if(data->buffer[i]>=48 && data->buffer[i]<=57)
        {
            if(delimiter == false)
            {
                data->fieldType[k] = 'n';
                data->fieldPosition[k] = i;
                data->fieldCount++;
                k++;
                delimiter = true;
            }

        }

        else
        {
           data->buffer[i]='\0';
           delimiter = false;
        }

        i++;
    }
}

char* getFieldString(UserData* data, uint8_t fieldNumber)
{
    char* result = &data->buffer[data->fieldPosition[fieldNumber]];
    return result;
}

int32_t getFieldInteger(UserData* data, uint8_t fieldNumber)
{
    int32_t result = 0;
    int idx = data->fieldPosition[fieldNumber];
    int i = 0;

    // Convert the field string to an integer
    while(data->buffer[idx+i]!='\0' && i<MAX_CHARS && data->fieldType[fieldNumber]=='n')
    {
        result = result*10 + (data->buffer[idx+i]-48);
        i++;
    }

    return result;
}

bool isCommand(UserData* data, const char strCommand[], uint8_t minArguments)
{
    int i =0;
    int j = 0;

    // Compare the user input with the command string
    while(data->buffer[i]!='\0' && strCommand[j]!='\0')
    {
        if(data->buffer[i]==strCommand[j])
        {
            i++;
            j++;
        }
        else
        {
            return false;
        }

    }

    // Check if the number of arguments is valid
    if(((data->fieldCount)-1)>=minArguments)
        return true;
    else
        return false;
}

char getUserInput(UserData* data)
{
    uint32_t count = 0;
    while(true)
    {
        char c = getcUart0();

        if(((c==8)||(c==127))&&(count > 0))
        {
            count--;
        }

        else if (c==13)
        {
            data->buffer[count]='\0';
            return 0;
        }

        else if (c>=32)
        {
            data->buffer[count] = c;
            count++;

             if(count==MAX_CHARS)
             {
                 data->buffer[count]='\0';
                 return 0;
             }

         }
    }
}

void initHw()
{
      initSystemClockTo40Mhz();

      SYSCTL_RCGCUART_R = SYSCTL_RCGCUART_R0;
      SYSCTL_RCGCGPIO_R = SYSCTL_RCGCGPIO_R3;
      SYSCTL_RCGCWTIMER_R |= SYSCTL_RCGCWTIMER_R2;
      _delay_cycles(3);

      enablePort(PORTD);
      enablePort(PORTF);

      GPIO_PORTF_DIR_R = GREEN_LED_MASK | BLUE_LED_MASK | RED_LED_MASK;
      GPIO_PORTF_DEN_R =  BLUE_LED_MASK | GREEN_LED_MASK | RED_LED_MASK;

      GREEN_LED = 0;
      RED_LED = 0;
      BLUE_LED = 0;
}

void dataIsr()
{
    BLUE_LED ^= 1;

    uint16_t rawMic1=0;
    uint16_t rawMic2=0;
    uint16_t rawMic3=0;
    uint16_t rawMic4=0;
    uint16_t rawSum1=0;
    uint16_t rawSum2=0;
    uint16_t rawSum3 =0;
    uint16_t rawSum4 =0;
    uint16_t MIC1Avg=0;
    uint16_t MIC2Avg=0;
    uint16_t MIC3Avg =0;
    uint16_t MIC4Avg =0;
    uint8_t index = 0;
    uint16_t i;
    uint16_t MICfil1[4];
    uint16_t MICfil2[4];
    uint16_t MICfil3[4];
    uint16_t MICfil4[4];
    float VinMic1 = 0;
    float VinMic2 = 0;
    float VinMic3 = 0;
    float VinMic4 = 0;

    rawMic1 = readAdc0Ss0();
    rawSum1 -= MICfil1[index];
    rawSum1 += rawMic1;
    MICfil1[index] = rawMic1;
    index = (index + 1) % 3;
    MIC1Avg = rawSum1/3;

    rawMic2 = readAdc0Ss0();
    rawSum2 -= MICfil2[index];
    rawSum2 += rawMic2;
    MICfil2[index] = rawMic2;
    index = (index + 1) % 4;
    MIC2Avg = rawSum2/4;

    rawMic3 = readAdc0Ss0();
    rawSum3 -= MICfil3[index];
    rawSum3 += rawMic3;
    MICfil3[index] = rawMic3;
    index = (index + 1) % 4;
    MIC3Avg = rawSum3/4;

    rawMic4 = readAdc0Ss0();
    rawSum4 -= MICfil4[index];
    rawSum4 += rawMic4;
    MICfil4[index] = rawMic4;
    index = (index + 1) % 4;
    MIC4Avg = rawSum4/4;

    mic1DacValue = 3.3*(((MIC1Avg) +0.5)/4096);
    mic2DacValue = 3.3*(((MIC2Avg) +0.5)/4096);
    mic3DacValue = 3.3*(((MIC3Avg) +0.5)/4096);
    mic4DacValue = 3.3*(((MIC4Avg) +0.5)/4096);

    mic1SplValue = ((20*log10(mic1DacValue/3.3) + SENSITIVITY)/20);
    mic2SplValue = ((20*log10(mic2DacValue/3.3) + SENSITIVITY)/20);
    mic3SplValue = ((20*log10(mic3DacValue/3.3) + SENSITIVITY)/20);
    mic4SplValue = ((20*log10(mic4DacValue/3.3) + SENSITIVITY)/20);

    ADC0_ISC_R |= ADC_ISC_IN0;
}

void calculateTdoa()
{
    uint16_t rawMic1, rawMic2, rawMic3, rawMic4;

    rawMic1=readAdc0Ss0();
    MIC2time = WTIMER1_TAV_R;
    rawMic2=readAdc0Ss0();
    MIC2time = WTIMER1_TAV_R;
    rawMic3=readAdc0Ss0();
    MIC3time = WTIMER1_TAV_R;
    rawMic4=readAdc0Ss0();
    MIC4time = WTIMER1_TAV_R;

    tdoa1 = MIC2time - MIC3time;
    tdoa2 = MIC1time - MIC3time;
    tdoa3 = MIC4time - MIC3time;

    aoa = 0.6*((tdoa1)/(tdoa2));
}

int myStrCmp(char *s1, char *s2)
{
    int i;
    for (i = 0; s1[i] && s2[i]; ++i)
    {
        if (s1[i] == s2[i] || (s1[i] ^ 32) == s2[i])
           continue;
        else
           break;
    }
    if (s1[i] == s2[i])
        return 0;
    if ((s1[i] | 32) < (s2[i] | 32))
        return -1;
    return 1;
}
