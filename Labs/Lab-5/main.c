// Include standard libraries and drivers for peripherals
#include <tm4c123gh6pm.h>
#include <gpio.h>
#include <clock.h>
#include <wait.h>
#include <nvic.h>
#include <uart0.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

// LED and port definitions
#define RED_LED     PORTF, 1
#define GREEN_LED   PORTF, 3

// Analog input pins
#define AIN0_CUSTOM PORTE, 3 // AIN0 - PE3
#define AIN1_CUSTOM PORTE, 2 // AIN1 - PE2
#define AIN2_CUSTOM PORTE, 1 // AIN2 - PE1
#define AIN3_CUSTOM PORTD, 3 // AIN4 - PD3

void initializeHardware();
void setReferenceVoltage(uint8_t new_val);

void ADCSequence1_Handler(void)
{
    // Disable comparator trigger to prevent re-triggering
    COMP_ACCTL0_R &= ~COMP_ACCTL0_TOEN;

    char buf[64]; // Buffer for storing formatted ADC values
    int i = 0;
    // Read ADC values
    for (i = 0; i < 4; i++) {
        uint16_t value = ADC0_SSFIFO1_R; // Read the ADC value from the FIFO
        snprintf(buf, sizeof(buf), "Microphone %d: %" PRIu16 "\n", i + 1, value);
        putsUart0(buf); // Print the formatted ADC value over UART
    }

    // Clear the ADC interrupt
    ADC0_ISC_R = ADC_ISC_IN1;

    // Re-enable comparator trigger
    COMP_ACCTL0_R |= COMP_ACCTL0_TOEN;
}

void initializeHardware()
{
    // Initialize system clock to 40MHz
    initSystemClockTo40Mhz();

    // Enable GPIO ports
    enablePort(PORTC);
    enablePort(PORTD);
    enablePort(PORTE);
    enablePort(PORTF);

    // Configure LED pins as output
    selectPinPushPullOutput(RED_LED);
    selectPinPushPullOutput(GREEN_LED);

    // Configure analog input pins
    selectPinAnalogInput(AIN0_CUSTOM);
    selectPinAnalogInput(AIN1_CUSTOM);
    selectPinAnalogInput(AIN2_CUSTOM);
    selectPinAnalogInput(AIN3_CUSTOM);

    // Enable comparator clock
    SYSCTL_RCGCACMP_R |= SYSCTL_RCGCACMP_R0;
    waitMicrosecond(3); // Delay for the comparator to stabilize

    // Configure comparator for triggering ADC
    COMP_ACCTL0_R = COMP_ACCTL0_TOEN | COMP_ACCTL0_ASRCP_REF;
    COMP_ACREFCTL_R = COMP_ACREFCTL_EN | COMP_ACREFCTL_RNG | (5 << COMP_ACREFCTL_VREF_S); // VREF set to 0.746V

    // Enable ADC clock
    SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R0;
    waitMicrosecond(16);

    // Configure ADC sequencer 1 for 4 samples, triggered by comparator 0
    ADC0_ACTSS_R &= ~ADC_ACTSS_ASEN1; // Disable SS1 during configuration
    ADC0_EMUX_R |= ADC_EMUX_EM1_COMP0;
    ADC0_SSMUX1_R = 0 | (1 << 4) | (2 << 8) | (3 << 12); // AIN0 -> AIN1 -> AIN2 -> AIN3
    ADC0_SSCTL1_R = ADC_SSCTL1_IE3 | ADC_SSCTL1_END3; // Enable interrupt, end after 4th sample

    // Enable ADC interrupts
    ADC0_IM_R |= ADC_IM_MASK1;
    ADC0_ISC_R = ADC_ISC_IN1;
    enableNvicInterrupt(INT_ADC0SS1); // Enable ADC0 sequence 1 interrupt in NVIC
}

void setReferenceVoltage(uint8_t new_val)
{
    COMP_ACCTL0_R &= ~COMP_ACCTL0_TOEN; // Disable comparator trigger

    // Adjust VREF based on new_val
    COMP_ACREFCTL_R = (COMP_ACREFCTL_R & ~COMP_ACREFCTL_VREF_M) | (new_val << COMP_ACREFCTL_VREF_S);

    COMP_ACCTL0_R |= COMP_ACCTL0_TOEN; // Re-enable comparator trigger
}

int main()
{
    // Initialize UART for output
    initUart0();
    setUart0BaudRate(115200, 40e6);

    // Initialize hardware peripherals
    initializeHardware();

    while (1)
    {
        // Main loop - wait for ADC interrupts to handle the rest
    }
}
