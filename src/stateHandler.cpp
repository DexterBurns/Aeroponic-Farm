#include <Arduino.h>
#include <atomic>

/* This file to handle all the different states, busy, idle, error. */

/* This is the structure for the Busy Idle and Error States */
enum class esp32State {
  
  Busy,
  Idle,
  Error
  
}; 

/* Set initial state to idle, on startup. Use scope operator 
    to set the current state of the system. */
static std::atomic<esp32State> esp32CurrentState{esp32State::Idle};

//Function to check if there is currently an error
void checkStatus(){

    if(esp32CurrentState.load() == esp32State::Error ){
        // Start shutting the system down. Call every system function's
        // shutdown variable. 
    }

    else if(esp32CurrentState.load() == esp32State::Busy ){

        /* System is busy performing a task. */
    }
    
}

void setStatus(esp32State incoming_state){

    //If ESP32 is busy, wait to set the state. 
    if(esp32CurrentState.load() == esp32State::Busy){

        /* We are busy, wait until we idle. Might leave it up to the
         caller to setStatus again. */
        return esp32CurrentState.load();
    }

    else if (esp32CurrentState.load() == esp32State::Error){

        /* we are in error state, no changes can be made */
        return esp32CurrentState.load();
    }

    // If we're in Idle State, feel free to set the system to busy mode, if the functions needs to
    else{

        return esp32CurrentState.load();

    }

}