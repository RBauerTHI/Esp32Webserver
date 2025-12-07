/******************************************************************************
 ** COPYRIGHT:           Rudi Bauer
 ** DESCRIPTION:    	 Humidity & Temperature module.
 ** DATE CREATED:        25.12.2022
  ******************************************************************************/

/******************************************************************************
  *   INCLUDE FILES
 ******************************************************************************/
#include "GlobalConfig.h"
#include "DHT.h"
#include "BIOS/Bios.h"
#include "FaultManager/FaultManager.h"

#include "ht.h"

/******************************************************************************
 *   DEFINES AND MACROS
 ******************************************************************************/
#define DHTTYPE DHT11 // DHT 11
//#define DHTTYPE DHT22 // DHT 22 (AM2302), AM2321
//#define DHTTYPE DHT21 // DHT 21 (AM2301)

#define TEMP_CELSIUS 	1
#define TEMP_FAHRENHEIT 2
#define HUMIDITY 		3
#define HEAT_INDEX 		4
#define DHT_ERROR 		99

/******************************************************************************
 *   LOCAL VARIABLES AND CONSTANTS
 ******************************************************************************/
// Initialize DHT sensor.
static DHT dht(DHT_PIN, DHTTYPE);
static float t, t_prev;
static float h, h_prev;
static float hic, hic_prev;

static uint8_t selector;
static float t_threshold; // threshold for temperature warning
static float delta = 0.1; // hysteresis	


/******************************************************************************
 *   EXPORTED VARIABLES AND CONSTANTS (AS EXTERN IN H-FILES)
 ******************************************************************************/
bool over_threshold = FALSE;
bool heat_alarm_enable = TRUE;

/******************************************************************************
*   PRIVATE FUNCTIONS
******************************************************************************/
void HeatMonitor()
{
	if (!over_threshold) // we are below threshold
	{
		if (t >= t_threshold) // threshold exceeded
		{
			over_threshold = TRUE;
//			UI_HeatAlarmSet();
		}
	}
	else // we are over the threshold
	{
		if (t < (t_threshold - delta)) // back below threshold - hysteresis
		{
			over_threshold = FALSE;
//			UI_HeatAlarmClear();
		}
	}
}

/******************************************************************************
  *   EXPORTED FUNCTIONS (AS EXTERN IN H-FILES)
 ******************************************************************************/
/*-----------------------------------------------------------------------------
 *  initialization dht sensor
 -----------------------------------------------------------------------------*/
void ht_init()
{
	selector = TEMP_CELSIUS;
	t = t_prev = h = h_prev = hic = hic_prev = 0;
	dht.begin();
}

/*-----------------------------------------------------------------------------
 *  recurring DHT process - 500ms
 -----------------------------------------------------------------------------*/
void ht_500ms()
{
	// Reading temperature or humidity takes about 20 milliseconds!
	// Sensor readings may also be up to 2 seconds 'old' (its a very slow sensor)
	// Therefore we only read/calculate one value in each cycle.

	switch (selector) //select, what to do in this cycle
	{
		case TEMP_CELSIUS:
			// Read temperature as Celsius (the default)
			t = dht.readTemperature();
			if (FaultDebounce(isnan(t),FC_DHT_TEMP))
			{
				#if (USE_SERIAL_DEBUG == TRUE)
				Log.errorln("HT: Error in DHT temp reading!");
				#endif
				selector = DHT_ERROR;
			}
			else 
			{
				selector = HUMIDITY; // for next cycle
			}
			// if we have a fault symptom, we stay on previous value, until symptom turns into error
			if (isnan(t)) t = t_prev; else t_prev = t; 

			#if (USE_SERIAL_DEBUG == TRUE)
			Log.noticeln("HT: Temp debounce state: %d", GetFaultDebounceStatus(FC_DHT_TEMP));
			Log.noticeln("HT: Temp debounce cnt  : %d", GetFaultDebounceCount(FC_DHT_TEMP));
			#endif
			break;

		case HUMIDITY:
			h = dht.readHumidity();  // read humidity
			// debounce result
			if (FaultDebounce(isnan(h),FC_DHT_HUM))
			{
				#if (USE_SERIAL_DEBUG == TRUE)
				Log.errorln("HT: Error in DHT humidity  reading!");
				#endif
				selector = DHT_ERROR;
			}
			else 
			{
				selector = HEAT_INDEX; // for next cycle
			}
			// if we have a fault symptom, we stay on previous value, until symptom turns into error
			if (isnan(h)) h = h_prev; else h_prev = h; 
			break;

		case HEAT_INDEX:
			// Compute heat index in Celsius (isFahreheit = false)
			hic = dht.computeHeatIndex(t, h, false);
			if (FaultDebounce(isnan(hic),FC_DHT_HIDX))
			{
				#if (USE_SERIAL_DEBUG == TRUE)
				Log.errorln("HT: Error in DHT hum index calculation!");
				#endif
				selector = DHT_ERROR;
			}
			else 
			{
				selector = TEMP_CELSIUS; // for next cycle
			}
			// if we have a fault symptom, we stay on previous value, until symptom turns into error
			if (isnan(hic)) hic = hic_prev; else hic_prev = hic; 
			break;

		case DHT_ERROR:
			// error handling tbd
			#if (USE_SERIAL_DEBUG == TRUE)
			Log.errorln("HT: Error during DHT data reading!!");
			#endif
			selector = TEMP_CELSIUS;
			break;

		default:
			break;
	}

	#if (USE_SERIAL_DEBUG == TRUE)
	Log.noticeln("HT: Temperature %F °C Humidity %F %% Heat index %F", t, h, hic);
	#endif

	// in case no error occurred, we can do the heat monitor function
	if ((selector != DHT_ERROR) && heat_alarm_enable) HeatMonitor();
}

/*-----------------------------------------------------------------------------
 *  providing the data
 -----------------------------------------------------------------------------*/
uint8_t HTgetTemperature(float *temperature){
	if (GetFaultErrorStatus(FC_DHT_TEMP)) 
	{
		#if (USE_SERIAL_DEBUG == TRUE)
		Log.errorln("HT: No valid temperature!");
		#endif
		return ERRCODE_DHT_FAILED;
	}
	*temperature = t;
	return ERRCODE_NONE;
}

uint8_t HTgetHumidity(float *humidity){
	if (GetFaultErrorStatus(FC_DHT_HUM)) 
	{
		#if (USE_SERIAL_DEBUG == TRUE)
		Log.errorln("HT: No valid humidity!");
		#endif
		return ERRCODE_DHT_FAILED;
	}
	*humidity = h;
	return ERRCODE_NONE;
}

uint8_t HTgetHeatIndex(float *heat_index)
{
	if (GetFaultErrorStatus(FC_DHT_HIDX)) 
	{
		#if (USE_SERIAL_DEBUG == TRUE)
		Log.errorln("HT: No valid heat index!");
		#endif
		return ERRCODE_DHT_FAILED;
	}
	*heat_index = hic;
	return ERRCODE_NONE;
}

/*-----------------------------------------------------------------------------
 *  setting Temperature (for test purposes)
 -----------------------------------------------------------------------------*/
void HTsetTemperature(float temperature)
{
	t = temperature;
}

/*-----------------------------------------------------------------------------
 *  setting Humidity (for test purposes)
 -----------------------------------------------------------------------------*/
void HTsetHumidity(float humidity)
{
	h = humidity;
}

/*-----------------------------------------------------------------------------
 *  setting Heat Index (for test purposes)
 -----------------------------------------------------------------------------*/
void HTsetHeatIndex(float heat_index)
{
	hic = heat_index;
}

/*-----------------------------------------------------------------------------
 *  interface to enable/disable heat alarm
 -----------------------------------------------------------------------------*/
void EnableHeatAlarm(bool enable)
{
	heat_alarm_enable = enable;
	if (!enable) over_threshold = FALSE; // if disabled, clear any alarm
	Log.noticeln("HT: Heatalarm %d", enable);

}

/*-----------------------------------------------------------------------------
 *  interface to check, if heat alarm is enabled
 -----------------------------------------------------------------------------*/
bool IsHeatAlarmEnabled(void)
{
	return heat_alarm_enable;
}

/*-----------------------------------------------------------------------------
 *  interface to set threshold value
 -----------------------------------------------------------------------------*/
void HTsetThreshold(float threshold)
{
	t_threshold = threshold;
//	BiosStoreTempThreshold(t_threshold);
	Log.noticeln("HT: T Threshold %F °C", t_threshold);
}

/*-----------------------------------------------------------------------------
 *  interface to get threshold value
 -----------------------------------------------------------------------------*/
void HTgetThreshold(float *threshold)
{
	*threshold = t_threshold;
}


