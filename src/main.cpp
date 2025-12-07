/******************************************************************************
 ** COPYRIGHT:           Rudi Bauer
 ** DESCRIPTION:    	 Bios
 ** DATE CREATED:        25.05.2025
  ******************************************************************************/

/******************************************************************************
  *   INCLUDE FILES
 ******************************************************************************/
#include <Arduino.h>
#include "GlobalConfig.h"
#include "BIOS/BiosImport.h"
#include "BIOS/Bios.h"
#include "BIOS/Wlan.h"
//#include "BIOS/BT.h"
#include "HT/ht.h"

/******************************************************************************
 *   DEFINES AND MACROS
 ******************************************************************************/

 /******************************************************************************
 *   LOCAL VARIABLES AND CONSTANTS
 ******************************************************************************/
const TickType_t xFreq100ms = pdMS_TO_TICKS(100); 
const TickType_t xFreq500ms = pdMS_TO_TICKS(500); 

TaskHandle_t tTask100ms; // create task handle
TaskHandle_t tTask500ms;
TaskHandle_t tSupervisor;

/******************************************************************************
 *   EXPORTED VARIABLES AND CONSTANTS (AS EXTERN IN H-FILES)
 ******************************************************************************/
char programVersion[] = "0.0.1";

/******************************************************************************
*   PRIVATE FUNCTIONS
******************************************************************************/

/*-----------------------------------------------------------------------------
 *  500ms Task
 -----------------------------------------------------------------------------*/
void Task500ms(void *parameter) 
{
    // Initialise the xLastWakeTime variable with the current time.
    TickType_t xLastWakeTime;
    xLastWakeTime = xTaskGetTickCount();

    // Infinite loop
    while(TRUE)
    {
        // Wait for the next cycle.
        vTaskDelayUntil( &xLastWakeTime, xFreq500ms );

        // Task content
        //digitalWrite(LED1_PIN, !digitalRead(LED1_PIN));
//        Serial.println("Tickcount 500ms: "+ String(xTaskGetTickCount()));
        ht_500ms();
    }
}

/*-----------------------------------------------------------------------------
 *  100ms Task
 -----------------------------------------------------------------------------*/
void Task100ms( void * parameter)
{
    // Initialise the xLastWakeTime variable with the current time.
    TickType_t xLastWakeTime;
    xLastWakeTime = xTaskGetTickCount();

    // Infinite loop
    while(TRUE)
    {
        // Wait for the next cycle.
        vTaskDelayUntil( &xLastWakeTime, xFreq100ms );

        // Task content
        digitalWrite(LED2_PIN, !digitalRead(LED2_PIN));
    }
}

/*-----------------------------------------------------------------------------
 *  Supervisor Task
 -----------------------------------------------------------------------------*/
void Supervisor( void * parameter)
{
    // Infinite loop
    while(TRUE)
    {
        delay(2000);
        Serial.print("TASK: ");
        Serial.print(pcTaskGetName(tTask100ms)); // Get task name with handler
        Serial.print(", High Watermark: ");
        Serial.print(uxTaskGetStackHighWaterMark(tTask100ms));
        Serial.println();
        Serial.print("TASK: ");
        Serial.print(pcTaskGetName(tTask500ms)); // Get task name with handler
        Serial.print(", High Watermark: ");
        Serial.print(uxTaskGetStackHighWaterMark(tTask500ms));
        Serial.println();    }
}
/********************************************************************/
// Initialization
/********************************************************************/
void setup() {
    BiosIoInit();
	BiosTimerInit();

    // create tasks: xTaskCreatePinnedToCore(TaskCode, "TaskName", StackSize, pParameters, Priority, pTaskHandle, CoreID);
    xTaskCreatePinnedToCore(Task500ms, "500ms", 2048, NULL, 1, &tTask500ms, 1);
    //xTaskCreatePinnedToCore(Task100ms, "100ms", 2048, NULL, 2, &tTask100ms, 0);
    xTaskCreatePinnedToCore(Supervisor, "Supervisor", 2048, NULL, 1, &tSupervisor, 1);

    vTaskSuspend(tSupervisor); // Suspend Supervisor task if not needed

    Serial.begin(115200);
    delay(1500);
	#if (USE_SERIAL_DEBUG == TRUE)
	// Initialize with log level and log output. 
    Log.begin(LOG_LEVEL_VERBOSE, &Serial);
	Log.noticeln("=== Welcome to MyEsp32 experiment version  %s === ", programVersion);
	#endif

    ht_init(); // initialize HT component
    WlanInit(); // initialize WLAN
//    BTInit();
}

/*-----------------------------------------------------------------------------
 *  Implement Timer ISR Callout
 -----------------------------------------------------------------------------*/
void TimerIsrCallout()
{
//  digitalWrite(LED_PIN, !digitalRead(LED_PIN));
//    Serial.println("Hello world!");
}


/*-----------------------------------------------------------------------------
 *  Endless loop
 -----------------------------------------------------------------------------*/
void loop() {

    WlanSwitchLed();
    //WlanScanner();
    //BTScanner();
}
