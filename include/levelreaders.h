#ifndef LEVELREADERS_H
#define LEVELREADERS_H

// Class to define the high or low state
enum class LVLHiOrLow {
    At_Threshold,
    Below_Threshold,
}

// Class to define nutrient level in the system
class LevelReader{

    private:

        
        LVLHiOrLow convertToLevel(int reading); //Takes the ADC reading and converts it to the level it is. 
        int level_reader_number;
         
    public: 

        LevelReader(int lvlreader_id); //init the level reader on creation of the object.
        LVLHiOrLow getState(); // State of the level reader
        

}

int initLevelReaders()


#endif