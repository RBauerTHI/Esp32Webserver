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
#include "LittleFS.h"
#include <Arduino_JSON.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>

#define UTC_OFFSET_IN_SECONDS 3600         // offset from greenwich time


// Replace with your network credentials
const char* ssid = "RudisBox";
const char* password = "20BoxStar_15";
const char* hostname = "RudisEsp32";

bool ledState = 0;
const int ledPin = 21;

char daysOfTheWeek[7][12] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// Create a WebSocket object
AsyncWebSocket ws("/ws");

// Json Variable to Hold Sensor Readings
JSONVar readings;
JSONVar led;
JSONVar dateTime;

// Define NTP Client to get time
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", UTC_OFFSET_IN_SECONDS);

// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 30000;

// Create a sensor object
DHT dht(25, DHT11);

// Init sensor
void initDHT(){
 dht.begin();
}

// Get Sensor Readings and return JSON object
String getSensorReadings(){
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
      String sensorReadings = getSensorReadings();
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
        if (receivedData.hasOwnProperty("duration")) {
          const char* localDuration = receivedData["duration"];
          Serial.println("Timer duration updated to: " + String(localDuration));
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

}

void loop() {
  if ((millis() - lastTime) > timerDelay) {
    String sensorReadings = getSensorReadings();
    Serial.println(sensorReadings);
    notifyClients(sensorReadings);
    String dateTime = getDateTime();
    Serial.println(dateTime);
    notifyClients(dateTime);
    lastTime = millis();

  }
  ws.cleanupClients();
}