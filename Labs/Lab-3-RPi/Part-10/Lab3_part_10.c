{\rtf1\ansi\ansicpg1252\cocoartf2709
\cocoatextscaling0\cocoaplatform0{\fonttbl\f0\fnil\fcharset0 HelveticaNeue;\f1\fnil\fcharset0 Monaco;\f2\fswiss\fcharset0 Helvetica;
}
{\colortbl;\red255\green255\blue255;\red255\green255\blue255;\red0\green0\blue0;}
{\*\expandedcolortbl;;\cssrgb\c100000\c100000\c100000;\cssrgb\c0\c0\c0;}
\margl1440\margr1440\vieww28600\viewh14820\viewkind0
\deftab560
\pard\pardeftab560\slleading20\partightenfactor0

\f0\fs26 \cf0 //-----------------------------------------------------------------------------\
// Yeabsra Gebremeskel\
// \
// Lab 3 part 10\
//-----------------------------------------------------------------------------\
\pard\pardeftab720\partightenfactor0

\f1\fs28 \cf2 \cb3 \expnd0\expndtw0\kerning0
\outl0\strokewidth0 \strokec2 \
\pard\tx720\tx1440\tx2160\tx2880\tx3600\tx4320\tx5040\tx5760\tx6480\tx7200\tx7920\tx8640\pardirnatural\partightenfactor0

\f2\fs24 \cf0 \cb1 \kerning1\expnd0\expndtw0 \outl0\strokewidth0 #include <stdlib.h>\
#include <stdio.h>\
\
#define BLUE_LED_PIN 17  // Define the GPIO pin for the blue LED (change as needed)\
#define GREEN_LED_PIN 18 // Define the GPIO pin for the green LED (change as needed)\
#define PUSH_BUTTON_PIN 23 // Define the GPIO pin for the push button (change as needed)\
\
// Function prototypes\
void exportGPIO(int pin);\
void setGPIODirection(int pin, const char* direction);\
void writeGPIOValue(int pin, int value);\
int readGPIOValue(int pin);\
void toggleBlueLED();\
\
int main(void)\
\{\
    printf("Initializing GPIO pins...\\n");\
    \
    // Export the GPIO pin to the user space\
    exportGPIO(BLUE_LED_PIN);\
\
    // Set the GPIO direction to "out" for output\
    setGPIODirection(BLUE_LED_PIN, "out");\
\
    // Write an initial value of 1 to the GPIO pin (turn the LED on)\
    writeGPIOValue(BLUE_LED_PIN, 1);\
\
    while (1)\
    \{\
        // Toggle the state of the blue LED\
        toggleBlueLED();\
    \}\
\}\
\
void exportGPIO(int pin)\
\{\
    FILE* exportFile = fopen("/sys/class/gpio/export", "w"); // Open the export file to export a GPIO pin to user space\
    fprintf(exportFile, "%d", pin); // Write the GPIO pin number to the export file to export it\
    fclose(exportFile);\
\}\
\
void setGPIODirection(int pin, const char* direction)\
\{\
    char path[50];\
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/direction", pin); // Create the path to the GPIO direction file for the specified pin\
    FILE* directionFile = fopen(path, "w"); // Open the direction file to set the GPIO direction\
    fprintf(directionFile, "%s", direction); // Write "out" to the direction file to configure the pin as an output\
    fclose(directionFile);\
\}\
\
void writeGPIOValue(int pin, int value)\
\{\
    char path[50];\
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin); // Create the path to the GPIO value file for the specified pin\
    FILE* valueFile = fopen(path, "w"); // Open the value file to write the GPIO value\
    fprintf(valueFile, "%d", value); // Write the specified value (0 or 1) to the GPIO pin\
    fclose(valueFile);\
\}\
\
int readGPIOValue(int pin)\
\{\
    char path[50];\
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin); // Create the path to the GPIO value file for the specified pin\
    FILE* valueFile = fopen(path, "r"); // Open the value file to read the GPIO value\
    int result;\
    fscanf(valueFile, "%d", &result); // Read the value (0 or 1) from the GPIO pin\
    fclose(valueFile);\
    return result;\
\}\
\
void toggleBlueLED()\
\{\
    int currentValue = readGPIOValue(BLUE_LED_PIN); // Read the current value of the blue LED GPIO pin\
    int newValue = 1 - currentValue; // Toggle the value (0 to 1 or 1 to 0)\
    writeGPIOValue(BLUE_LED_PIN, newValue); // Write the new value to the blue LED GPIO pin to toggle its state\
\}\
}