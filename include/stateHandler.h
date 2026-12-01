#ifndef STATEHANDLER_H
#define STATEHANDLER_H


/* This is the structure for the Busy Idle and Error States */
enum class esp32State {
  
  Busy,
  Idle,
  Error
  
}; 


void checkStatus();

void setStatus(esp32State, bool);


#endif