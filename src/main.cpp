/*********
  Rui Santos & Sara Santos - Random Nerd Tutorials
  Complete instructions at https://RandomNerdTutorials.com/esp32-websocket-server-sensor/
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files.
  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
*********/
#include <Arduino.h>
#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <Arduino_JSON.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <time.h>

#define UTC_OFFSET_IN_SECONDS 3600         // offset from greenwich time

// Structure for timing data; size = 11 bytes
typedef struct
{
	uint8_t OnHour;
	uint8_t OnMinute;
	uint8_t OnSecond;
	uint8_t OffHour;
	uint8_t OffMinute;
	uint8_t OffSecond;
	uint8_t ValveId;
	uint16_t OnInterval;
	uint16_t OffInterval;
} SwitchPoint_t;

// Replace with your network credentials
const char* ssid = "RudisBox";
const char* password = "20BoxStar_15";
const char* hostname = "RudisEsp32";

bool ledState = 0;
const int ledPin = 21;

char daysOfTheWeek[7][12] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

SwitchPoint_t SwitchPoint[16];

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// Create a WebSocket object
AsyncWebSocket ws("/ws");

// Json Variable to Hold Sensor Readings
JSONVar readings;
JSONVar led;
JSONVar dateTime;
JSONVar switchpoint;

// Define NTP Client to get time
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", UTC_OFFSET_IN_SECONDS);

// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 30000;

struct tm timeinfo;
char timeString[10];

// Create a sensor object
DHT dht(25, DHT11);

// Init sensor
void initDHT(){
 dht.begin();
}

// Get Sensor Readings and return JSON object
String getWeatherData(){
  readings["temperature"] = String(dht.readTemperature());
  readings["humidity"] =  String(dht.readHumidity());
  String jsonString = JSON.stringify(readings);
  return jsonString;
}

// Get Sensor Readings and return JSON object
String getDateTime(){
  dateTime["weekday"] = daysOfTheWeek[timeClient.getDay()];
  dateTime["formattedTime"] = timeClient.getFormattedTime();
//  dateTime["hour"] =  String(timeClient.getHours());
//  dateTime["minute"] =  String(timeClient.getMinutes());
//  dateTime["second"] =  String(timeClient.getSeconds());
  String jsonString = JSON.stringify(dateTime);
  return jsonString;
}

// Get Sensor Readings and return JSON object
String getSwitchpoint(uint8_t spId){
  // Fill switchpoint JSON object
  // On Time
  timeinfo.tm_hour = SwitchPoint[spId-1].OnHour;
  timeinfo.tm_min = SwitchPoint[spId-1].OnMinute;
  timeinfo.tm_sec = SwitchPoint[spId-1].OnSecond;
  // create string in HH:MM:SS format
  strftime(timeString, 3, "%H", &timeinfo);
  timeString[2] = ':';
  strftime(timeString + 3, 3, "%M", &timeinfo);
  timeString[5] = ':';
  strftime(timeString + 6, 3, "%S", &timeinfo);
  // add to JSON object
  switchpoint["onTime"] = timeString;
  // Off Time
  timeinfo.tm_hour = SwitchPoint[spId-1].OffHour;
  timeinfo.tm_min = SwitchPoint[spId-1].OffMinute;
  timeinfo.tm_sec = SwitchPoint[spId-1].OffSecond;
  // create string in HH:MM:SS format
  strftime(timeString, 3, "%H", &timeinfo);
  timeString[2] = ':';
  strftime(timeString + 3, 3, "%M", &timeinfo);
  timeString[5] = ':';
  strftime(timeString + 6, 3, "%S", &timeinfo);
  // add to JSON object
  switchpoint["offTime"] = timeString;
  // add Valve ID to JSON object
  switchpoint["valveId"] = SwitchPoint[spId-1].ValveId;
  // now create string and return it
  String jsonString = JSON.stringify(switchpoint);
  return jsonString;
}


// Initialize LittleFS
void initLittleFS() {
  if (!LittleFS.begin(true)) {
    Serial.println("An error has occurred while mounting LittleFS");
  }
  Serial.println("LittleFS mounted successfully");
}

void notifyClients(String message) {
  ws.textAll(message);
}

// Initialize WiFi
void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE, INADDR_NONE);
  WiFi.setHostname(hostname);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(1000);
  }
  if (MDNS.begin(hostname)) {
  Serial.println("MDNS responder started. Access at: http://RudisEsp32.local");
} else {
  Serial.println("Error starting MDNS");
}
  Serial.print("\nESP32 IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("ESP32 HostName: ");
  Serial.println(WiFi.getHostname());
  Serial.print("RRSI: ");
  Serial.println(WiFi.RSSI());
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    String message = (char*)data;

    // Check if the message is "getReadings"
    if (strcmp((char*)data, "getReadings") == 0) {
      //if it is, send current sensor readings
      String sensorReadings = getWeatherData();
      Serial.print(sensorReadings);
      notifyClients(sensorReadings);
    }
    else if (strcmp((char*)data, "getDateTime") == 0) {
      //if it is, send current dateTime
      String dateTime = getDateTime();
      Serial.print(dateTime);
      notifyClients(dateTime);
    }
    else if (strcmp((char*)data, "toggle") == 0) {
      ledState = !ledState;
      digitalWrite(ledPin, ledState);
      led["state"] = ledState ? "1" : "0";
      Serial.print(JSON.stringify(led));
      notifyClients(JSON.stringify(led));
    }
    else {
      // Otherwise, assume it's a JSON object with duration info
      JSONVar receivedData = JSON.parse(message);
      if (JSON.typeof(receivedData) == "object") {
        if (receivedData.hasOwnProperty("hours")) {
          unsigned int intlocalHours = (unsigned int)atoi(receivedData["hours"]);
          const char* localHours = receivedData["hours"];
          const char* localMinutes = receivedData["minutes"];
          const char* localSeconds = receivedData["seconds"];
          Serial.println("Timer duration updated to: " + String(localHours) + ":" + String(localMinutes) + ":" + String(localSeconds));
          Serial.println("Hours integer: " + String(intlocalHours));
        }
        else if (receivedData.hasOwnProperty("changeSpId")) {
          unsigned int localSpId = (unsigned int)atoi(receivedData["changeSpId"]);
          Serial.println(getSwitchpoint(localSpId));
          notifyClients(getSwitchpoint(localSpId));
        }
        else if (receivedData.hasOwnProperty("spId")) {
          unsigned int localSpId = (unsigned int)atoi(receivedData["spId"]);
          if (0 <= localSpId && localSpId <= 16) {
            const char* localOnTime = receivedData["onTime"];
            SwitchPoint[localSpId-1].OnHour = (unsigned int)atoi(localOnTime);
            SwitchPoint[localSpId-1].OnMinute = (unsigned int)atoi(localOnTime+3);
            SwitchPoint[localSpId-1].OnSecond = (unsigned int)atoi(localOnTime+6);
            const char* localOffTime = receivedData["offTime"];
            SwitchPoint[localSpId-1].OffHour = (unsigned int)atoi(localOffTime);
            SwitchPoint[localSpId-1].OffMinute = (unsigned int)atoi(localOffTime+3);
            SwitchPoint[localSpId-1].OffSecond = (unsigned int)atoi(localOffTime+6);
            SwitchPoint[localSpId-1].ValveId = (unsigned int)atoi(receivedData["valveId"]);
            Serial.println(getSwitchpoint(localSpId));
            notifyClients(getSwitchpoint(localSpId));
          } else {
            Serial.println("Invalid SwitchPoint ID");
          }
        }
      }
    }
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      break;
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

void initWebSocket() {
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  initDHT();
  initWiFi();
  initLittleFS();
  initWebSocket();

  // Web Server Root URL
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(LittleFS, "/index.html", "text/html");
  });

  server.serveStatic("/", LittleFS, "/");

  // Start server
  server.begin();

  timeClient.begin();
  
  // The function timeClient.update() syncs the local time to the NTP server. In the video I call this in the main loop. However, NTP servers dont like it if 
  // they get pinged all the time, so I recommend to only re-sync to the NTP server occasionally. In this example code we only call this function once in the
  // setup() and you will see that in the loop the local time is automatically updated. Of course the ESP/Arduino does not have an infinitely accurate clock, 
  // so if the exact time is very important you will need to re-sync once in a while.
  timeClient.update();

	// set some default values for 1st SPs; for testing purpose only
  // format:   OnHour | OnMinute | OffHour | OffMinute | ValveId | OnInterval | OffIntervald
	SwitchPoint[0] = {03, 10, 00, 03, 10, 20, 0, 2, 2};
	SwitchPoint[1] = {03, 10, 40, 03, 11, 00, 1, 5, 5};
	SwitchPoint[2] = {03, 11, 20, 03, 12, 00, 0, 5, 5};
  
}

void loop() {
  if ((millis() - lastTime) > timerDelay) {
    String sensorReadings = getWeatherData();
    Serial.println(sensorReadings);
    notifyClients(sensorReadings);
    String dateTime = getDateTime();
    Serial.println(dateTime);
    notifyClients(dateTime);
    lastTime = millis();

  }
  ws.cleanupClients();
}