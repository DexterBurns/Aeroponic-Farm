#include <Arduino.h>
#include <atomic>
#include "stateHandler.h"

/* This file to handle all the different states, busy, idle, error. */

/* Set initial state to idle, on startup. Use scope operator 
    to set the current state of the system. */
static std::atomic<esp32State> esp32CurrentState{esp32State::Idle};

//Function to check if there is currently an error
void checkStatus(){

    //Getting the current state, just as a holder, because many functions will be calling this and it might need to be atomic.
    std::atomic<esp32State> current_state.store(esp32CurrentState.load());

    if(esp32CurrentState.load() == esp32State::Error ){
        // Start shutting the system down. Call every system functions
        // shutdown variable.
        return current_state.load();
    }

    else if(esp32CurrentState.load() == esp32State::Busy ){

        /* System is busy performing a task. */
        return current_state.load();
    }

    // Don't just assume the system is idle
    else if(esp32CurrentState.load() == esp32State::Idle){
        return current_state.load(); 
    }

    // System is in an invalid state
    else{
        return current_state.load();
    }
    
}

// Function to set current status of the ESP32
void setStatus(esp32State incoming_state, bool set_release){

    // Only if the function is calling to release the busy flag, can it start another task. And only if the 
    // system is in idle mode. set_release = false = Asking to set state.
    // set_release = true = Asking to release state (from busy to idle for example). Only the calling function should be able 
    // to do that. set_release = true should only ever be true if a function is done doing what it has to do. 

    //If ESP32 is busy, wait to set the state. 
    if(esp32CurrentState.load() == esp32State::Busy){

        /* We are busy, wait until we idle. Might leave it up to the caller to setStatus again. */
        // make it so that only if we are releasing the state, can a task change from busy to idle.

        if (set_release == true){
            esp32CurrentState.store(incoming_state);
        }

        return esp32CurrentState.load();
    }

    // Should not be able to release error state.
    else if (esp32CurrentState.load() == esp32State::Error){

        /* we are in error state, no changes can be made */
        return esp32CurrentState.load();
    }

    // If we're in Idle State, feel free to set the system to busy mode, if the functions needs to set to busy.
    else{

        esp32CurrentState.store(incoming_state);
        return esp32CurrentState.load();

    }

}