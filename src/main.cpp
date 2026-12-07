#include <Arduino.h>
#include "button.h"
#include "motor.h"
#include "ptransducer.h"
#include "serialComms.h"
#include "solenoids.h"
#include "tasks.h"
#include "scheduler.h"
#include <Preferences.h>

// Define buzzer pin
#define BUZZER_PIN 21

/* End */


bool motor_flag = false;
uint32_t curr_pressure = 0;

TaskHandle_t task1_handle = NULL; // Handler for task 

bool state_flag = false; //for the button state message

// put function prototypes here:
void setSolenoid(int, int);
void activateMotor(int, int);
void activateAllSolenoids(int);
void activate1by1Solenoids(int);
bool getStartState(int);
void calculatePressureTask(void *parameters);
int state_count = 0;
bool bttn_state = HIGH; // Initial state of button

// variables related RTOS Task1
void task1(void *parameter);
bool task1_flag = false;
struct TaskData {
  int task_chosen = 0;
  int task_time = 0;
  bool task_state = false;
} task1_parameters;

int misting_interval = 300000; //5 minutes in milliseconds
int misting_time = 5000; //5 seconds
bool day_night_flag;

//For holding saved data 
Preferences misting_params_main;
int saved_interval_main;
int saved_length_main;
int saved_daynight_main;
int continue_cycle_main;

//Dont forget to add the other errors that could happen.
enum class SystemFunctionError {
  Transducer_OverPressure,
  ADC_InitFail,
}


void setup() {

  // put your setup code here, to run once:
  Serial.begin(115200);
  delay(200);                         // give USB/UART a moment to init
  Serial.println("BOOT");
  
  Serial.printf("Total heap: %d bytes\n", ESP.getHeapSize());
  Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
  Serial.printf("Total PSRAM: %d bytes\n", ESP.getPsramSize());
  Serial.printf("Free PSRAM: %d bytes\n", ESP.getFreePsram());

  //Initialize ADC. should always be th first thing initialized and checked
  int adc_init = initADC();

  // If the ADC failed...
  if(adc_init == -1){

      FailSafeMode();
      
  }
  
  // Should be a function here to call a check pressure transducer readings, see if they are in a safe range.
  // Init Solenoids
  initSolenoids();
  
  bool transducer_init =  initTransducer();

  if (transducer_init == false){

    FailSafeMode();

  } //Make this function exist. If readings are above our threshold, depressurize the system to a lower PSI. 

  // Check the height of the nutrients are too low, throw an error and call for more nutrients to be added.
  checkLevelReaderS(); 
  checkNutrientLevels();

  //Setting pinmode of Start pin
  initButton();

  //Init of all functions
  initSolenoids();
  initTransducer();
  initMotor();

  pinMode(BUZZER_PIN, OUTPUT);
  tone(BUZZER_PIN, 100);
  delay(250);
  noTone(BUZZER_PIN);

  // Create RTOS Task that will constantly calculate and monitor pressure
  xTaskCreate(calculatePressureTask, "Pressure Calc", 2048, NULL, 4, NULL);
  
  // Init Scheduler parameters
  schedulerInit();
  // Init main misting parameters
  misting_params_main.begin("mstng_prms", false);
  saved_interval_main = misting_params_main.getInt("mst_ntrvl", 300000); // Default to 5 minutes if value not found
  saved_length_main = misting_params_main.getInt("mst_lngth", 5000); // Default to 5 seconds if value not found
  saved_daynight_main = misting_params_main.getInt("day_night", 1); // Default to day mode if value not found
  continue_cycle_main = misting_params_main.getInt("cont_cycle", 0); // Default to not continue cycle after power loss

}

// Keep in mind, all functions will be run via FreeRTOS. 
void loop() {

  bttn_state = readButton();
  //If start pin is LOW (button pressed) we can start the system. 
  if (bttn_state == LOW && task1_parameters.task_state == false){

    Serial.printf("Start button has been pressed. State: %d\n", bttn_state); //ONce start button has been pressed.
    int task_msg;
    int task_time;
    int comm_result = 0;
    comm_result = readFromSerial(task_msg, task_time); //Get the task and task time 
    int runnerResult = taskParser(task_msg); //Get which task it is we're asking for.

    if (comm_result == -1){ //message failed
      Serial.printf("Comms have failed, returning back to wait mode.");
    }
  
    //Command picked was successful and comms successful
    else if(runnerResult == 1 && comm_result != -1){
      
      //Setting task parameters 
      task1_parameters.task_chosen = task_msg;
      task1_parameters.task_time = task_time;

      //flag to make sure we dont run the task twice
      if(task1_parameters.task_state == false){
        //Creating a separate FreeRTOS task to run the task for the system we want. 
        xTaskCreate(task1, "Task 1", 4096, &task1_parameters, 5, NULL);
        task1_parameters.task_state = true;
        

      }

      else if(task1_parameters.task_state == true){
        Serial.printf("Task Still running. Please Wait");
      }
      
    }

    else if(runnerResult == 8){ //we know the day/night task was requested. get more information
        readFromSerialforDayandNightParameters(misting_interval, misting_time, day_night_flag, misting_params_main);
        misting_params_main.putInt("cont_cycle", 1); //Set flag to continue cycle after power loss
        dayNightMistingCycle(misting_interval, misting_time, day_night_flag, misting_params_main);
    }

    else{
      Serial.printf("Comms Unuseccessful. Restarting.");
      vTaskDelay(pdMS_TO_TICKS(5000)); //Ease on cpu cycles
    }

    state_flag = false; //We can print the button state again now.

  }
  
  //If start pin in HIGH (button is unpressed) we loop until it is
  else if (bttn_state == HIGH && continue_cycle_main == 0)
  {
    
      Serial.printf("Start Button State: %d\n", bttn_state);
      state_flag = true;
      int pressure_reading = getPressureInPSI(); //might be 0 at start
      Serial.printf("Pressure Reading: %d\n", pressure_reading);
      vTaskDelay(pdMS_TO_TICKS(500));

      //Print all saved parameters for debug
      Serial.printf("Saved Misting Interval: %d ms\n", saved_interval_main);
      Serial.printf("Saved Misting Length: %d ms\n", saved_length_main);
      Serial.printf("Saved Day/Night Flag: %d\n", saved_daynight_main);
      Serial.printf("Continue Cycle after Power Loss Flag: %d\n", continue_cycle_main);

  }

  else if (continue_cycle_main == 1 && bttn_state == HIGH && task1_parameters.task_state == false){
    saved_daynight_main = misting_params_main.getInt("day_night", 1); // Refresh in case it was changed
    saved_interval_main = misting_params_main.getInt("mst_ntrvl", 300000); // Refresh in case it was changed
    saved_length_main = misting_params_main.getInt("mst_lngth", 5000); // Refresh in case it was changed
    Serial.println("Resuming previous cycle after power loss.");
    Serial.printf("Using saved parameters - Interval: %d ms, Length: %d ms, Day/Night(0=day, 1=night): %d\n", saved_interval_main, saved_length_main, saved_daynight_main);
    dayNightMistingCycle(saved_interval_main, saved_length_main, saved_daynight_main, misting_params_main);
    misting_params_main.putInt("cont_cycle", 0); //means we broke out of the cycle so dont reenter
    continue_cycle_main = 0; //just incase
  }

  else{
    Serial.println("Task is already running. Please wait until it is finished.");
    vTaskDelay(pdMS_TO_TICKS(1000)); //Ease on cpu cycles
  }
}

void task1(void *parameters){

  TaskData *task_data = (TaskData *)parameters; //Casting back to our original type
  int parser_response = taskRunner(task_data->task_chosen, task_data->task_time, 0, 0, false, misting_params_main); //Calling the task we want performed.

  if(parser_response == 1){
    Serial.println("Successful run.Closing RTOS Task.\n");
  }

  else{
    Serial.println("Failed run. Closing RTOS Task.\n");
  }

  task_data->task_state = false;

  vTaskDelete(NULL); //delete task after we are done with it
  
}

// Task that perpetually calculates pressure in psi
void calculatePressureTask(void *parameters){

  for(;;){

    //Calculate Pressure
    int success = calculatePressure();
    
  }

}

// Failsafe mode incase something fails
void FailSafeMode(SystemFunctionError passed_error){

  String error = "empty"; 
  //Maybe a struct here where we could say which function failed to init. 
  switch (passed_error) {
    case SystemFunctionError::TransducerOverPressure: error = "Overpressure";
    case SystemFunctionError::ADC_InitFail: error = "ADC Init Fail"; 
  }

  message = "Activated Failsafe mode. Init Failed. Error is:"
  message += error;

  while(true){
    //Depressurize the system, forever until reset
    Serial.println(message);
    activatePValve(100000);
  }

}
