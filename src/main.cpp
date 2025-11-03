#include <Arduino.h>
#include "Typedef.h"
#include "BiosImport.h"
#include "Bios.h"

/********************************************************************/
// Initialization
/********************************************************************/
void setup() {

	BiosIoInit();
	BiosTimerInit();

  Serial.begin(115200);
  delay(1500);
	Serial.println("Experimental init");
}

/*-----------------------------------------------------------------------------
 *  Implement Timer ISR Callout
 -----------------------------------------------------------------------------*/
void TimerIsrCallout()
{
  digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  Serial.println("Hello world!");
}


/*-----------------------------------------------------------------------------
 *  Endless loop
 -----------------------------------------------------------------------------*/
void loop() {
}
