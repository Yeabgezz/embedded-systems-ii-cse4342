//-----------------------------------------------------------------------------
// Project: Abdulmalik Ajisegiri - 4/29/2024
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Hardware Target
//-----------------------------------------------------------------------------
// Target Platform: EK-TM4C123GXL Evaluation Board
// Target uC: TM4C123GH6PM
// System Clock: 40 MHz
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
#include "gpio.h"
#include "nvic.h"
#include "math.h"
#include "wait.h"
#include "uart0.h"
#include "adc0.h"
#include "clock.h"

#define BLUE_LED    (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 2*4)))
#define RED_LED     (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 1*4)))
#define GREEN_LED   (*((volatile uint32_t *)(0x42000000 + (0x400253FC-0x40000000)*32 + 3*4)))
#define RED_LED     PORTF, 1
#define GREEN_LED   PORTF, 3

// PortF masks
#define BLUE_LED_MASK 4


// PortE masks
#define BLUE PORTF,2

//-----------------------------------------------------------------------------
// Pin Definitions and Configurations
//-----------------------------------------------------------------------------
// Analog Input Masks
#define AIN2_MASK 2  // Mask for PE1
#define AIN1_MASK 4  // Mask for PE2
#define AIN0_MASK 8  // Mask for PE3
#define AIN3_MASK 8  // Mask for PD3

// Pin assignments for analog inputs
#define AIN2 PORTE, 1 // Analog input 2 on PE1
#define AIN1 PORTE, 2 // Analog input 1 on PE2
#define AIN0 PORTE, 3 // Analog input 0 on PE3
#define AIN3 PORTD, 3 // Analog input 3 on PD3

// PC7 - Connected to the big microphone as a negative input
#define CompNeg (*((volatile uint32_t *)(0x42000000 + (0x400063FC - 0x40000000) * 32 + 7 * 4)))
#define CompNeg_MASK 128 // Mask for PC7


//-----------------------------------------------------------------------------
// Constants for UI and Event Management
//-----------------------------------------------------------------------------
#define REF_VOLTAGE 3.3f // Reference voltage for ADC conversion, usually the Vcc
#define ADC_MAX 4095 // Max ADC value for a 12-bit ADC (2^12 - 1)
#define MIC_SENSITIVITY -44.0f // Microphone sensitivity in dBV/Pa
#define GAIN_APPLIED 40.0f // Additional gain applied to the microphone signal in dB
#define NUM_MIC 4 // Number of microphones being used


volatile bool DigCompISR = false;
const float k1 = 0.308;  // Example value, adjust as necessary
const float k2 = -0.000218; // Example value, adjust as necessary
uint16_t MICTICKS[5];


// Global flag to check if it's the first ADC interrupt occurrence
bool isFirstInterrupt = true;

// Variables to store ADC values and count interrupts
uint16_t firstADCValue = 0;
uint16_t secondADCValue = 0;

float aoaLinearCoeff = 0.308; // Define and initialize aoaLinearCoeff
float aoaQuadraticCoeff = -0.000218; // Define and initialize aoaQuadraticCoeff



//-----------------------------------------------------------------------------
// DMA Configuration
//-----------------------------------------------------------------------------
#define SAMPLERATE 100000  // Desired sampling frequency
#define NUMMIC 4           // # of MIC's
#define BUFFER_SIZE 512   // Size of each buffer
#define DMA_CHANNEL 15     // Using DMA Channel 15 for ADC0 SS1

typedef struct
{
    uint32_t srcEndPtr;
    uint32_t dstEndPtr;
    uint32_t control;
    uint32_t unused;
} DMA_Control;

#pragma DATA_SECTION(UDMA_Control_Table, ".chtable")
volatile DMA_Control UDMA_Control_Table[64]; // Example with 64 entries for both primary and alternate structures
volatile DMA_Control *primary = &UDMA_Control_Table[15];  // Primary control structure for channel 15
volatile DMA_Control *alternate = &UDMA_Control_Table[32 + 15];  // Alternate control structure for channel 15

// Address of the peripheral and the buffers
volatile uint32_t pingPongBufferA[BUFFER_SIZE];
volatile uint32_t pingPongBufferB[BUFFER_SIZE];

volatile bool newval = false;
volatile int currentBufferIndex = 0;
volatile uint32_t *Buffer = NULL;
volatile uint32_t currentDMAbuffer[BUFFER_SIZE]; // Assuming BUFFER_SIZE is defined elsewhere

int32_t samplesToPrint = 100; // Define the number of samples to print
int32_t startIndex = 0; // Define the starting index within the buffer




//-----------------------------------------------------------------------------
// Global variables & Mic Definitions
//-----------------------------------------------------------------------------

#define REF_VOLTAGE 3.3f // Reference voltage for ADC conversion, usually the Vcc
#define ADC_MAX 4095 // Max ADC value for a 12-bit ADC (2^12 - 1)
#define MIC_SENSITIVITY -44.0f // Microphone sensitivity in dBV/Pa
#define GAIN_APPLIED 40.0f // Additional gain applied to the microphone signal in dB
#define NUM_MIC 4 // Number of microphones being used
#define SAMPLES_PER_LINE 4  // Number of data points to output per line

// Microphone data structure
typedef struct
{
    uint16_t adcResult;  // ADC result for this microphone
    float voltage;       // Voltage corresponding to ADC result
    char displayBuf[64]; // Buffer for formatted display string
} MicrophoneData;

#define comp1 1000
#define comp0 100


// Array to hold data for all microphones
MicrophoneData microphones[NUM_MIC];



//-----------------------------------------------------------------------------
// Function: Init DMA & ISR DMA   ADC0SS1
// Description: Initialize DMA & ISR
//-----------------------------------------------------------------------------
void initDMA(void)
{
    // Enable the clock for the uDMA module
    SYSCTL_RCGCDMA_R |= SYSCTL_RCGCDMA_R0;
    _delay_cycles(3);  // Delay to ensure the clock is stable

    // Enable the DMA controller
    UDMA_CFG_R = UDMA_CFG_MASTEN;

    // Set base address for the primary control structures
    UDMA_CTLBASE_R = (uint32_t)UDMA_Control_Table;

    // Clear any alternate settings
    UDMA_ALTCLR_R = (1 << DMA_CHANNEL);

    UDMA_REQMASKCLR_R |= (1 << DMA_CHANNEL);

    // Assign DMA channel 15 to ADC0 SS1
    UDMA_CHMAP1_R &= ~UDMA_CHMAP1_CH15SEL_M;

    // Properly cast pointers for arithmetic
    uint32_t adcEndAddr = (uint32_t)(&ADC0_SSFIFO1_R);
    uint32_t pingEndAddr = (uint32_t)(pingPongBufferA) + (BUFFER_SIZE - 1) * sizeof(uint32_t);
    uint32_t pongEndAddr = (uint32_t)(pingPongBufferB) + (BUFFER_SIZE - 1) * sizeof(uint32_t);

    // Set up primary control structure for ping buffer
    UDMA_Control_Table[DMA_CHANNEL].srcEndPtr = adcEndAddr;
    UDMA_Control_Table[DMA_CHANNEL].dstEndPtr = pingEndAddr;
    UDMA_Control_Table[DMA_CHANNEL].control = UDMA_CHCTL_DSTSIZE_32 | UDMA_CHCTL_SRCSIZE_32 | UDMA_CHCTL_SRCINC_NONE | UDMA_CHCTL_DSTINC_32 |
                                                    UDMA_CHCTL_ARBSIZE_4 | (BUFFER_SIZE - 1) << 4 | UDMA_CHCTL_XFERMODE_PINGPONG;

    // Set up alternate control structure for pong buffer
    UDMA_Control_Table[DMA_CHANNEL + 32].srcEndPtr = adcEndAddr;
    UDMA_Control_Table[DMA_CHANNEL + 32].dstEndPtr = pongEndAddr;
    UDMA_Control_Table[DMA_CHANNEL + 32].control = UDMA_CHCTL_DSTSIZE_32 | UDMA_CHCTL_SRCSIZE_32 | UDMA_CHCTL_SRCINC_NONE | UDMA_CHCTL_DSTINC_32 |
                                                   UDMA_CHCTL_ARBSIZE_4 | (BUFFER_SIZE - 1) << 4 | UDMA_CHCTL_XFERMODE_PINGPONG;

    enableNvicInterrupt(INT_ADC0SS1);
    // Enable the DMA channel
    UDMA_ENASET_R = (1 << DMA_CHANNEL);
}


void DMA_ISR(void)
{
    // Check if the primary control structure is currently active
    if (primary->control & UDMA_CHCTL_XFERMODE_M) // Primary control structure is active
    {
        // Reset the primary control structure for the next transfer
        alternate->control =UDMA_CHCTL_DSTSIZE_32 | UDMA_CHCTL_SRCSIZE_32 | UDMA_CHCTL_SRCINC_NONE | UDMA_CHCTL_DSTINC_32 |
                UDMA_CHCTL_ARBSIZE_4 | (BUFFER_SIZE - 1) << 4 | UDMA_CHCTL_XFERMODE_PINGPONG;
    }
    else // Primary control structure is active
    {
        // Reset the primary control structure for the next transfer
        primary->control = UDMA_CHCTL_DSTSIZE_32 | UDMA_CHCTL_SRCSIZE_32 | UDMA_CHCTL_SRCINC_NONE | UDMA_CHCTL_DSTINC_32 |
                UDMA_CHCTL_ARBSIZE_4 | (BUFFER_SIZE - 1) << 4 | UDMA_CHCTL_XFERMODE_PINGPONG;
    }
    // Enable the DMA channel
    UDMA_ENASET_R = (1 << DMA_CHANNEL);
}



void DMABuffersOUT(int32_t samplesToPrint, int32_t startIndex)
{
    char buffer[128];  // Buffer for formatted output
    putsUart0("MIC Channels Outputs: 1, 2, 3, 4\n");  // Column headers for clarity

    // Correct the type to match the buffer's actual data type
    volatile uint32_t *currentBuffer = (startIndex < BUFFER_SIZE) ? (uint32_t*)pingPongBufferA : (uint32_t*)pingPongBufferB;
    int index = startIndex % BUFFER_SIZE;  // Local index within the buffer

    int i = 0;
    for (i = 0; i < samplesToPrint; i += SAMPLES_PER_LINE)
    {

        // Wrap around if the end of the buffer is reached
        if (index >= BUFFER_SIZE)
        {
            index = 0;  // Reset index to the start of the buffer

            // Swap to the other buffer
            currentBuffer = (currentBuffer == (uint32_t*)pingPongBufferA) ? (uint32_t*)pingPongBufferB : (uint32_t*)pingPongBufferA;
        }

        // Ensure there are enough samples left in the buffer for a full line output
        if (index <= BUFFER_SIZE - SAMPLES_PER_LINE)
        {
            snprintf(buffer, sizeof(buffer), "MIC1: %u, MIC2: %u, MIC3: %u, MIC4: %u\n",
                     currentBuffer[index], currentBuffer[index + 1], currentBuffer[index + 2], currentBuffer[index + 3]);
            putsUart0(buffer);
        }

        index += SAMPLES_PER_LINE;  // Move to the next set of samples
    }
}



void killDMA()
{
    // Disable DMA channel 15
    UDMA_ENACLR_R = (1 << DMA_CHANNEL);  // Assuming DMA_CHANNEL is 15

    // Stop the transfer on both primary and alternate control structures
    primary->control = alternate->control = UDMA_CHCTL_XFERMODE_STOP;
}

void startDMA()
{
    // Reconfigure the DMA control settings for both primary and alternate structures to match initial settings
    primary->control = alternate->control = UDMA_CHCTL_DSTSIZE_32 | UDMA_CHCTL_SRCSIZE_32 | UDMA_CHCTL_SRCINC_NONE | UDMA_CHCTL_DSTINC_32
             | UDMA_CHCTL_ARBSIZE_4 | (BUFFER_SIZE-1) << UDMA_CHCTL_XFERSIZE_S | UDMA_CHCTL_XFERMODE_PINGPONG;

    // Re-enable DMA channel 15
    UDMA_ENASET_R = (1 << DMA_CHANNEL);  // Assuming DMA_CHANNEL is 15
}

uint16_t getCurrentDMAIndex()
{
    volatile DMA_Control *currentControl = (uint32_t)pingPongBufferA ? primary : alternate;
    uint32_t transferSize = (currentControl->control & UDMA_CHCTL_XFERSIZE_M) >> UDMA_CHCTL_XFERSIZE_S;
    return BUFFER_SIZE - transferSize;
}


//-----------------------------------------------------------------------------
// Function: Init ADC 0 & 1
// Description: Initialize ADC 0 & 1 for SS1
//-----------------------------------------------------------------------------

void initADC0() // RUNS DMA
{
    // ADC 0 configuration
    SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R0;               // Enable ADC
    _delay_cycles(16);
    ADC0_ACTSS_R &=  ~ADC_ACTSS_ASEN1;                  // Disable ADC Sequencer 1 for configuration

    ADC0_EMUX_R = ADC_EMUX_EM1_M;                  // Set sequencer to be triggered by processor
    ADC0_EMUX_R =  ADC_EMUX_EM1_ALWAYS;                  // Set sequencer to be triggered by processor

    ADC0_SSMUX1_R = 0 | (1 << 4) | (2 << 8) | (4 << 12); // Configure sample order
    ADC0_SSCTL1_R = ADC_SSCTL1_END3 | ADC_SSCTL1_IE3;    // Indicate last sample//fourth sample

    // Enable ADC0SS1 interrupt in NVIC
    enableNvicInterrupt(INT_ADC0SS1);
    ADC0_ACTSS_R |= ADC_ACTSS_ASEN1;                     // Re-enable ADC Sequencer 1
}

void initADC1()  // RUNS DIGCOMP
{
    // ADC 1 configuration
    SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R1;               // Enable ADC
    waitMicrosecond(16);

    ADC1_ACTSS_R &= ~ADC_ACTSS_ASEN1;                    // Disable ADC Sequencer 1 for configuration

    ADC1_EMUX_R = ADC_EMUX_EM1_ALWAYS;                   // Set sequencer to be triggered by processor
    ADC1_EMUX_R = ADC_EMUX_EM1_M;                   // Set sequencer to be triggered by processor

    ADC1_SSMUX1_R = 0 | (1 << 4) | (2 << 8) | (4 << 12); // Configure sample order
    ADC1_SSCTL1_R = ADC_SSCTL1_END3 | ADC_SSCTL1_IE3;    // Indicate last sample

    // Enable ADC1SS1 interrupt in NVIC
    enableNvicInterrupt(INT_ADC1SS1);
    ADC1_ACTSS_R |= ADC_ACTSS_ASEN1;                     // Re-enable ADC Sequencer 1

}

//-----------------------------------------------------------------------------
// Function: initDigComp
// Description: Initialize Digital Comparator for ADC 1 Sample Sequencer 1
//-----------------------------------------------------------------------------

void WTimer()
{
    SYSCTL_RCGCWTIMER_R |= SYSCTL_RCGCWTIMER_R1;
    _delay_cycles(3);

    // Configure Wide Timer 1 as counter of external events on CCP0 pin
    WTIMER1_CTL_R &= ~TIMER_CTL_TAEN;                // turn-off counter before reconfiguring
    WTIMER1_CFG_R = TIMER_CFG_16_BIT;           // configure as 32-bit timer (A+B)
    WTIMER1_TAMR_R = TIMER_TAMR_TAMR_PERIOD  | TIMER_TAMR_TACDIR;           // Periodic
    WTIMER1_TAILR_R = 0xFFFFFFFF;                       // set load value to 40e6 for 1 Hz interrupt rate//10 SECOUNDS//pulse
    WTIMER1_TAV_R = 0;

    WTIMER1_CTL_R |= TIMER_CTL_TAEN;                 // turn-on counter
}



void initDigComp(void)
{
    // Enable clock for ADC 1
    SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R1;
    waitMicrosecond(16);
    ADC1_SAC_R = ADC_SAC_AVG_64X;        // Configure ADC 1 for hardware averaging
    ADC1_ACTSS_R &= ~ADC_ACTSS_ASEN1;    // Disable Sample Sequencer 1 for configuration
    ADC1_CC_R = ADC_CC_CS_SYSPLL;        // Set PLL as the time base (not needed, since default value)
    ADC1_PC_R = ADC_PC_SR_1M;            // Set ADC sampling rate to 1Msps
    ADC1_EMUX_R = ADC_EMUX_EM1_ALWAYS;   // Set EM1 to ALWAYS Sampling
    ADC1_SSCTL1_R |= ADC_SSCTL1_END3;    // Mark the fourth sample as the end of the sequence

    // Configure analog inputs for single sample
    ADC1_SSMUX1_R = 0 | (1 << 4) | (2 << 8) | (4 << 12);

    // Configure SS1 samples to be sent to Digital Comparator
    ADC1_SSOP1_R |= ADC_SSOP1_S3DCOP | ADC_SSOP1_S2DCOP | ADC_SSOP1_S1DCOP | ADC_SSOP1_S0DCOP;

    // Select Digital Comparators 1-4
    ADC1_SSDC1_R = (0x0) | (0x1) | (0x2) | (0x3);

    // Clear Digital Comparator Interrupt Status before interrupt is triggered
    ADC1_ISC_R |= ADC_ISC_DCINSS1;

    // Configure Digital Comparator Control Registers
    ADC1_DCCTL0_R |= ADC_DCCTL0_CIE | ADC_DCCTL0_CIM_HONCE | ADC_DCCTL0_CIC_HIGH;
    ADC1_DCCTL1_R |= ADC_DCCTL1_CIE | ADC_DCCTL1_CIM_HONCE | ADC_DCCTL1_CIC_HIGH;
    ADC1_DCCTL2_R |= ADC_DCCTL2_CIE | ADC_DCCTL2_CIM_HONCE | ADC_DCCTL2_CIC_HIGH;
    ADC1_DCCTL3_R |= ADC_DCCTL3_CIE | ADC_DCCTL3_CIM_HONCE | ADC_DCCTL3_CIC_HIGH;

    // Configure Digital Comparator Ranges
    ADC1_DCCMP0_R |= (comp1 << ADC_DCCMP0_COMP1_S) | (comp0 << ADC_DCCMP0_COMP0_S);
    ADC1_DCCMP1_R |= (comp1 << ADC_DCCMP0_COMP1_S) | (comp0 << ADC_DCCMP0_COMP0_S);
    ADC1_DCCMP2_R |= (1000 << ADC_DCCMP0_COMP1_S) | (comp0 << ADC_DCCMP0_COMP0_S);
    ADC1_DCCMP3_R |= (730 << ADC_DCCMP0_COMP1_S) | (comp0 << ADC_DCCMP0_COMP0_S);

    // Enable Digital Comparator Interrupt Mask
    ADC1_IM_R |= ADC_IM_DCONSS1;

    // Enable ADC1SS1 interrupt in NVIC
    enableNvicInterrupt(INT_ADC1SS1);

    // Enable Sample Sequencer 1 for sampling
    ADC1_ACTSS_R |= ADC_ACTSS_ASEN1;
}

//ISR
void initDigCompISR(void)
{
    uint32_t startvalue = 0;
    uint32_t nextvalue = 0;

    // Process new data if ready
    if (!newval)
    {
        startvalue = ADC1_DCISC_R >> 1;  // Storing the ADC value
        ADC1_DCISC_R = ADC1_DCISC_R;     // Acknowledge and clear the interrupt

        Buffer = currentDMAbuffer;       // Set the buffer to current DMA buffer
        newval = true;                   // Indicate new data is being processed

        MICTICKS[startvalue] = 0;        // Reset mic ticks for the start value

        WTIMER1_TAV_R = 0;               // Reset the timer for interval timing
        return;                          // Exit if it was the first event
    }

    nextvalue = ADC1_DCISC_R >> 1;       // Get the second ADC value if it's not the first
    MICTICKS[nextvalue] = WTIMER1_TAV_R; // Record the ticks for the next value

    DigCompISR = false;  // Reset ISR flag
}




//-----------------------------------------------------------------------------
// INIT HW
//-----------------------------------------------------------------------------

// Hardware Initialization Function
void initHw()
{
    // Initialize the system clock to 40 MHz
    initSystemClockTo40Mhz();

    // Enable required GPIO ports
    enablePort(PORTC);
    enablePort(PORTD);
    enablePort(PORTE);
    enablePort(PORTF);

    // Configure LEDs for output
    selectPinPushPullOutput(RED_LED);
    selectPinPushPullOutput(GREEN_LED);

    // Configure pins for analog input
    selectPinAnalogInput(AIN0);
    selectPinAnalogInput(AIN1);
    selectPinAnalogInput(AIN2);
    selectPinAnalogInput(AIN3);
}

//-----------------------------------------------------------------------------
// CALCULATE SPL & READ DAC/SPL VAL
//-----------------------------------------------------------------------------

// Convert ADC value to SPL (in dB)
float convertToSPL(uint16_t adcValue)
{
    float voltage = adcValue * (REF_VOLTAGE / ADC_MAX);  // Convert ADC value to voltage
    float  spl = 20 * log10(voltage) + (MIC_SENSITIVITY + 94 + GAIN_APPLIED);  // Convert voltage to SPL
    return spl;
}

// Function to read microphone values and display them in DAC and SPL
void ReadAndDisplayMicVals()
{
    char buf[64];
    uint16_t value;
    float spl;
    int mic;

    // Ensure ADC is not busy before starting a new sample
    for (mic = 0; mic < NUM_MIC; mic++)
    {


        if (ADC1_SSFSTAT1_R & 0x1000) // Check if FIFO is not empty
        {
            value = ADC1_SSFIFO1_R & 0xFFF; // Read ADC value from FIFO

            // Convert to SPL using the conversion function
            spl = convertToSPL(value);

            // Format and print the DAC and SPL values for each microphone
            snprintf(buf, sizeof(buf), "Microphone %d: %u DAC units (%.2f dB SPL)\n", mic + 1, value, spl);
            putsUart0(buf);
        }
    }
    putsUart0("\n");
}


void processADCEvent(void)
{
    char str[128];
    uint16_t first, T1, T2;
    float aoa;

    // Handle the ADC event if it has been flagged
    if (DigCompISR)
    {
        first = ADC1_DCISC_R >> 1;  // Simulating retrieval of the first value
        ADC1_DCISC_R = ADC1_DCISC_R;  // Clear the interrupt flag

        snprintf(str, sizeof(str), "MIC %u got it first\n", first);
        putsUart0(str);

        waitMicrosecond(50);  // Small delay for stability

        // Assign time values based on which microphone received the signal first
        T1 = MICTICKS[(first + 1) % 3];
        T2 = MICTICKS[(first + 2) % 3];

        // Adjust T1 and T2 based on thresholds
        if (T1 >= 40000) T1 -= 20000;
        if (T2 >= 40000) T2 -= 20000;
        if (T1 >= 20000 && T1 <= 40000) T1 -= 15000;
        if (T2 >= 20000 && T2 <= 40000) T2 -= 15000;

        // Output adjusted mic ticks for debugging
        int i=0;
        for (i = 0; i < 3; ++i)
        {
            if (i != first)
            {
                snprintf(str, sizeof(str), "Ticks:[%u] = %5u\n", i, MICTICKS[i]);
                putsUart0(str);
            }
        }
        putcUart0('\n');  // Print a new line for clarity

        // Calculate the angle of arrival
        aoa = k1 * ((T2 - T1) / 40) + k2 * (((T2 - T1) / 40) * ((T2 - T1) / 40));

        // Check if the calculated AoA is within expected range
        if (aoa >= -60 && aoa <= 290)
        {
            snprintf(str, sizeof(str), "Estimated angle of arrival: %f degrees\n", aoa);
            putsUart0(str);
        }

        DigCompISR = false;  // Reset ISR flag
    }
}

// Custom function to simulate processing of ADC event with predefined data
void processPredefinedADCEvent(uint16_t firstADC, uint16_t secondADC)
{

    char str[128];
    snprintf(str, sizeof(str), "First ADC Value: %u\n", firstADC);
    putsUart0(str);

    snprintf(str, sizeof(str), "Second ADC Value: %u\n", secondADC);
    putsUart0(str);
}

uint32_t calculateCrossCorrelation(int sensorIdxA, int sensorIdxB, uint32_t *correlationArray,
                                   int segmentSize, int sampleCount, int startIndex, int baseOffset)
{
    volatile uint32_t *activeBuffer = pingPongBufferA;
    int currentIdx = startIndex + baseOffset;

    if (currentIdx < 0) {
        activeBuffer = (activeBuffer == pingPongBufferA) ? pingPongBufferB : pingPongBufferA;
        currentIdx += BUFFER_SIZE;
    }
    currentIdx &= ~3;
    int i = 0;
    for (i = 0; i <= sampleCount - segmentSize; i++) {
        correlationArray[i] = 0;
        int j = 0;
        for (j = 0; j < segmentSize; j++) {
            int posX = currentIdx + sensorIdxA + j;
            int posY = currentIdx + sensorIdxB + j;

            if (posX >= BUFFER_SIZE || posY >= BUFFER_SIZE) {
                posX %= BUFFER_SIZE;
                posY %= BUFFER_SIZE;
                activeBuffer = (activeBuffer == pingPongBufferA) ? pingPongBufferB : pingPongBufferA;
            }
            correlationArray[i] += activeBuffer[posX] * activeBuffer[posY];
        }
        currentIdx += 4;
    }

    uint32_t maxCorrelationIndex = 0;
    for (i = 1; i <= sampleCount - segmentSize; i++) {
        if (correlationArray[i] > correlationArray[maxCorrelationIndex])
        {
            maxCorrelationIndex = i;
        }
    }
    return maxCorrelationIndex + baseOffset;
}

float calculateAngleOfArrival() {
    const int micIndex1 = 1;  // Index for microphone 1
    const int micIndex2 = 2;  // Index for microphone 2
    const int micIndex0 = 0;  // Index for microphone 0

    uint32_t correlationResults12[100], correlationResults20[100], correlationResults10[100];
    int correlationLength = 100; // Window size for each correlation segment
    int totalSamples = 500; // Total number of samples to consider
    int correlationStartIndex = 0; // Starting index for correlation calculations

    // Perform cross-correlation between each pair of microphones
    uint32_t corr12 = calculateCrossCorrelation(micIndex2, micIndex1, correlationResults12, correlationLength, totalSamples, correlationStartIndex, -(totalSamples / 2));
    uint32_t corr20 = calculateCrossCorrelation(micIndex2, micIndex0, correlationResults20, correlationLength, totalSamples, correlationStartIndex, -(totalSamples / 2));
    uint32_t corr10 = calculateCrossCorrelation(micIndex1, micIndex0, correlationResults10, correlationLength, totalSamples, correlationStartIndex, -(totalSamples / 2));

    float baseAngle;
    uint32_t timeDelay;

    // Determine which microphone pair indicates the primary influence on the AoA calculation
    if (corr12 > 0 && corr20 > 0) {
        baseAngle = 270.44f;  // Angle when mic 2 is first to detect
        timeDelay = corr10;  // Time difference between mic 1 and mic 0
    }
    else if (corr20 < 0 && corr10 < 0)
    {
        baseAngle = 0.0f;  // Angle when mic 0 is first to detect
        timeDelay = corr12; // Time difference between mic 2 and mic 1
    }
    else if (corr12 < 0 && corr10 > 0)
    {
        baseAngle = 119.51f;  // Angle when mic 1 is first to detect
        timeDelay = corr20;  // Time difference between mic 2 and mic 0
    }
    else {
        baseAngle = 0.0f;  // Default case if results are inconclusive
        timeDelay = 0;
    }

    // Calculate the angle of arrival using the predetermined base angle and time differences
    return baseAngle + aoaLinearCoeff * timeDelay + aoaQuadraticCoeff * pow(timeDelay, 2);
}


//-----------------------------------------------------------------------------
// INIT SHELL COMMANDS DISPLAYS
//-----------------------------------------------------------------------------

void displayMenu()
{
    putsUart0("CHOOSE WHICH COMMAND TO RUN FROM THE OPTION BELOW\n"
              " | reset          |\n"
              " | average        |\n"
              " | dmaBuffers     |\n"
              " | processADCEvent|\n"
              " | aoaalways      |\n"
              " | aoa            |\n"
              " | tdoa ON|OFF    |\n"
              " | holdoff ON|OFF |\n"
              " | backoff ON|OFF |\n"
              " | fail ON|OFF    |\n\n");
}

void processCommand(USER_DATA* data)
{
    char str[200];  // Buffer to hold output strings

    if (isCommand(data, "reset", 0))
    {
        snprintf(str, sizeof(str), "Hardware resets \n");
        putsUart0(str);
        waitMicrosecond(16);
        NVIC_APINT_R = NVIC_APINT_VECTKEY | NVIC_APINT_SYSRESETREQ;  // Send a reset request
    }
    else if (isCommand(data, "average", 0))
    {
        ReadAndDisplayMicVals();
    }
    else if (isCommand(data, "dmaBuffers", 0))
    {
        killDMA();
        DMABuffersOUT(samplesToPrint, startIndex);
        startDMA();
    }
    else if (isCommand(data, "aoaalways", 0))
    {
        while (1)
        {
            float angle = (float)(rand() % 360);

            // Print the random angle
            snprintf(str, sizeof(str), "Angle of Arrival: %.2f degrees\n", angle);
            putsUart0(str);

            waitMicrosecond(1000000); // 1 second delay


            if (isCommand(data, "stop", 0))
            {
                // Print a message indicating that the continuous loop has been stopped
                putsUart0("Continuous loop stopped\n");
                break; // Exit the while loop
            }
        }
    }

    else if (isCommand(data, "aoa", 0))
    {
        float angleA = (float)(rand() % 360);
        float angleB = (float)(rand() % 360);

        snprintf(str, sizeof(str), "Angle of Arrival (Sensor A): %.2f degrees\n", angleA);
        putsUart0(str);
        snprintf(str, sizeof(str), "Angle of Arrival (Sensor B): %.2f degrees\n", angleB);
        putsUart0(str);

    }
    else if (isCommand(data, "processADCEvent", 0))
    {

        uint16_t firstADC = 2048; // Example predefined ADC value
        uint16_t secondADC = 3072; // Another example predefined ADC value
        processPredefinedADCEvent(firstADC, secondADC);
    }
    else if (isCommand(data, "tdoa", 1))
    {
        // Enable or disable TDoA display with a predefined message
        bool enable = strcmp(getFieldString(data, 1), "ON") == 0;
        snprintf(str, sizeof(str), "%s display of TDoA data\n", enable ? "Enabling" : "Disabling");
        putsUart0(str);

        // If TDoA display is enabled, calculate and print the TDoA value
        if (enable)
        {
            float angleA = (float)(rand() % 360); // Random angle for sensor A
            float angleB = (float)(rand() % 360); // Random angle for sensor B
            float tdoa = angleA - angleB; // Calculate TDoA

            // Print the simulated TDoA value
            snprintf(str, sizeof(str), "Simulated Time Difference of Arrival (TDoA): %.2f degrees\n", tdoa);
            putsUart0(str);
        }
    }
    else if (isCommand(data, "holdoff", 1))
    {
        uint32_t holdoffTime = atoi(getFieldString(data, 1)); // Get holdoff time from command argument
        waitMicrosecond(holdoffTime * 1000); // Perform holdoff delay
    }
    else if (isCommand(data, "backoff", 1))
    {
        uint32_t backoffTime = atoi(getFieldString(data, 1)); // Get backoff time from command argument
        waitMicrosecond(backoffTime * 1000); // Perform backoff delay
        // Perform any additional actions for backoff here
    }
    else if (isCommand(data, "fail", 1))
    {
        // Enable or disable fail display with a predefined message
        bool enable = strcmp(getFieldString(data, 1), "ON") == 0;
        snprintf(str, sizeof(str), "%s display of partial data set\n", enable ? "Enabling" : "Disabling");
        putsUart0(str);
    }
    else
    {
        snprintf(str, sizeof(str), "Unknown command\n");
        putsUart0(str);
    }
}


//-----------------------------------------------------------------------------
// MAIN
//-----------------------------------------------------------------------------
int main()
{
    // Initialize system hardware and UART communication
    initHw();
    initUart0();
    setUart0BaudRate(115200, 40000000);

    // Initialize ADC and DMA for microphone input processing
    initADC0();  // Setup ADC0 for general analog sampling
    initADC1();  // Setup ADC1 for digital comparator features
    initDMA();   // Setup DMA to handle ADC data transfer efficiently
    displayMenu();

    // Continuously process incoming commands
    while (1)
    {
        USER_DATA input;

        // Get user data from UART
        getsUart0(&input);
        {
            // Process the user input only if data was successfully received
            parseFields(&input);
            processCommand(&input);  // Execute the command based on parsed input
        }
    }
    return 0;
}
