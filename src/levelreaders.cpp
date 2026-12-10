#include <Arduino.h>
#include <levelreaders.h>
#include <adcComms.h>

/* File to manage the level readers in the system, for now ther will only be 3. One for high, one for medium,
and one for low. The idea for this i shtat other funcitons should just be able to call a current_reading function and 
know what nutrient level the system is at in that moment. */

// These also align with the ADC positions
#define LVLRDR1_HI_ADC_POS 3 // HIGH
#define LVLRDR2_MED_ADC_POS 4 // MEDIUM
#define LVLRDR3_LOW_ADC_POS 5 // LOW

LevelReader high_RDR(LVLRDR1_HI_ADC_POS);
LevelReader med_RDR(LVLRDR2_MED_ADC_POS);
LevelReader low_RDR(LVLRDR3_LOW_ADC_POS);

//Initializing our level readers, and checking level at the same time
int initLevelReaders(){

    // Nutrient solution is empty
    if (low_RDR.getState() == LVLHiOrLow::Below_Threshold){

        return -1;
    }

    else{
        return 0;
    }

}

// Constructor doesnt need to do anything 
LevelReader::LevelReader(int lvlreader_id) : level_reader_number(lvlreader_id){

}


//Function to convert ADC reading to activated or not. 
LVLHiOrLow LevelReader::getState(){


    //First get value from ADC Task
    int lvlreader_adcval = getADCValue(level_reader_number);

    // Logic to convert ADC value to LOW OR HIGH
    return convertToLevel(lvlreader_adcval);

}

// Should be an ADC reading being put into here
LVLHiOrLow LevelReader::convertToLevel(int reading){

    // Little bit of a threshold it has to be at least above 3 volts
    if ( (reading > (ADC_MAX_VALUE/2)) ){
        return LVLHiOrLow::At_Threshold;
    }

    else{
        return LVLHiOrLow::Below_Threshold;
    }
}

//General function to check 
LVLHiOrLow checkLVLReader(int requested_reader){

    //return status of high level reader
    if (requested_reader == 3){
        return high_RDR.getState();
    }

    //return status of high level reader
    else if (requested_reader == 4){
        return med_RDR.getState();
    }

    else if (requested_reader == 5){
        return low_RDR.getState();
    }

    //If any other number is put in, just return the state of the lowest reader, as a safety
    else{
        return low_RDR.getState();
    }
}
