// Motor Debug Header Files
#ifndef PTRANSDUCER_H
#define PTRANSDUCER_H

#include <Arduino.h>
#include <movingAvg.h>
#include <Preferences.h>
#include <Smoothed.h> // Sensor smoothing library

//Spec for the cheap transducers. 0.5V on no pressure, 4.5V on max pressure
class Transducer{
    private:
        float pressurePSI;
        const int max_PSI; // Max PSI of the transducer


    public:
        Transducer(int id, int max_PSI_of_transducer);

        int getPressureInPSI(); //Gets PSI value of the transducer
        int getPressureInADC(); //Gets ADC value of the transducer
        bool checkOverPressure(); // Function to check if the transducers are above pressure

        const int transducer_id; //ID for the transducer = position on ADC
        int minADCVal;
        int maxADCVal; 
};



struct pressureStruct {
    Smoothed <int> currentPressure_ADC; //moving avg of pressure in ADC values
    Smoothed <int> currentPressure_PSI; //moving avg of pressure in PSI
    Smoothed <int> minPressure_ADC; //used to calclate the average of the minimum pressure, once
    Smoothed <int> maxPressure_ADC; //used to calculate the avg of the maximum pressure, once

    int psi_minPressure  = 0;
    int psi_maxPressure  = 100;
    int adc_minPressure  = 900; // default value for 0 psi from ADC, this is just to hold the calculated moving average, in the event this is the first time startup
    int adc_maxPressure  = 3000; //default value for 100 psi from ADC, to hold the calculated moving average

    void pressureStructInit();
};

// For global access
extern pressureStruct pressureData;

void initTransducer();
// Function to read transducer in that moment
int readTransducer();
int pressureMap(int);
int calculatePressure();
int pressurizeToMaxPSI();
int findPressureRangeWithADC();
int getPressureInPSI();
// Function to make a moving average of the last five transducer readings
int avgdTransducerReadings();

void testPSILimits_debug(unsigned long, int);

// Function to help facilitate getting the ptransducer values
// and matching it with the pressure read on the manual pressure reader
void config_pTransducer_debug(int);

// New Functions
bool checkAllTransducersForOverPressure();



#endif