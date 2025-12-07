/******************************************************************************
 ** COPYRIGHT:           Rudi Bauer
 ** DESCRIPTION:    	 Bios
 ** DATE CREATED:        25.05.2025
  ******************************************************************************/

/******************************************************************************
 *  COMPILER SWITCHES
 ******************************************************************************/

/******************************************************************************
  *   INCLUDE FILES
 ******************************************************************************/
#include <WiFi.h> // for ESP32
#include <ESPAsyncWebServer.h>

#include "Bios.h"
#include "HT/ht.h"
#include "Wlan.h"

/******************************************************************************
 *   DEFINES AND MACROS
 ******************************************************************************/
#define PORT 80
#define WIFI_TIMEOUT_MS 2000
#define WIFI_CREATE_OWN_NETWORK 0  // 1: Access Point mode, 0: Station mode

/******************************************************************************
 *   LOCAL VARIABLES AND CONSTANTS
 ******************************************************************************/
/* Station Mode: Connect to existing network */
#if WIFI_CREATE_OWN_NETWORK == 0
const char* ssid = "RudisBox";
const char* pass = "20BoxStar_15";
#else
/* Access Point Mode: Create own network */
const char* ssid = "MyEsp32";
const char* pass = "_MyEsp32_";
#endif
/* */
WiFiServer server(PORT); // WebServer server(PORT); for ESP32
 
// Variable to store the HTTP request
String header;

//variables to store the current LED states
String stateLed1 = "off";
String stateLed2 = "off";

// Current time
unsigned long currentTime = millis();
// Previous time
unsigned long previousTime = 0;
// Define timeout time in milliseconds
const long timeoutTime = WIFI_TIMEOUT_MS;

// data for reading sensor values
static uint8_t errorCode = 0;
static float value = 0.0; // value from HT component

/******************************************************************************
 *   EXPORTED VARIABLES AND CONSTANTS (AS EXTERN IN H-FILES)
 ******************************************************************************/

/******************************************************************************
*   PRIVATE FUNCTIONS
******************************************************************************/

/******************************************************************************
  *   EXPORTED FUNCTIONS (AS EXTERN IN H-FILES)
 ******************************************************************************/
/*-----------------------------------------------------------------------------
 *  Init function
 -----------------------------------------------------------------------------*/
void WlanInit() {

    uint8_t wifi_timeout = 0;

    // Set WiFi to station mode and disconnect from an AP if it was previously connected.
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

#if WIFI_CREATE_OWN_NETWORK == 0
    /* Station mode */
    Serial.print("Connecting to: ");
    Serial.println(ssid);
    WiFi.begin(ssid, pass);
   
    while((WiFi.status() != WL_CONNECTED) && (wifi_timeout < WIFI_TIMEOUT_MS/500)) 
    {
        delay(500); 
        Serial.print(".");
        wifi_timeout++;
    }
    Serial.println("");
    Serial.println("WiFi connected");
    Serial.print("IP-Address of ESP32 module: ");
    Serial.println(WiFi.localIP());

 #else
    /* Access point mode */
    Serial.println("Configuring access point...");
    // You can remove the password parameter if you want the AP to be open.
    // a valid password must have more than 7 characters
    if (!WiFi.softAP(ssid, pass)) {
        Serial.println("Soft AP creation failed.");
        while (1);
    }
    IPAddress myIP = WiFi.softAPIP();
    Serial.print("AP IP address: ");
    Serial.println(myIP);
 #endif  

    server.begin();
    Serial.println("Server started");
}
/*-----------------------------------------------------------------------------
 * Switch LED via WLAN
 -----------------------------------------------------------------------------*/
void WlanSwitchLed() 
{
  WiFiClient client = server.available();  // listen for incoming clients

  if (client) {                     // if you get a client,
    currentTime = millis();
    previousTime = currentTime;
    Serial.println("New Client.");  // print a message out the serial port
    String currentLine = "";        // make a String to hold incoming data from the client

    while (client.connected() && currentTime - previousTime <= timeoutTime) 
    {    // loop while the client's connected
      currentTime = millis();

      if (client.available()) 
      {     // if there's bytes to read from the client,
        char c = client.read();     // read a byte, then
        Serial.write(c);            // print it out the serial monitor
        header += c;

        if (c == '\n') {            // if the byte is a newline character

          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();

            // turns the GPIOs on and off
            if (header.indexOf("GET /Led1/on") >= 0) {
              stateLed1 = "on";
              digitalWrite(LED1_PIN, HIGH);               // turns the LED on
            } else if (header.indexOf("GET /Led1/off") >= 0) {
              stateLed1 = "off";
              digitalWrite(LED1_PIN, LOW);                //turns the LED off
            }
            
            if (header.indexOf("GET /Led2/on") >= 0) {
              stateLed2 = "on";
              digitalWrite(LED2_PIN, HIGH);               // turns the LED on
            } else if (header.indexOf("GET /Led2/off") >= 0) {
              stateLed2 = "off";
              digitalWrite(LED2_PIN, LOW);                //turns the LED off
            }

            // Display the HTML web page
            client.println("<!DOCTYPE html><html>");
            client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<link rel=\"icon\" href=\"data:,\">");
            // CSS to style the on/off buttons
            client.println("<style>html { font-family: monospace; display: inline-block; margin: 0px auto; text-align: center;}");
            client.println(".button { background-color: yellowgreen; border: none; color: white; padding: 16px 40px;");
            client.println("text-decoration: none; font-size: 32px; margin: 2px; cursor: pointer;}");
            client.println(".button2 {background-color: gray;}</style></head>");

            client.println("<body><h1>ESP32 Web Server</h1>");
            client.println("<p>Control LED State</p>");

            if (stateLed1 == "off") {
              client.println("<p><a href=\"/Led1/on\"><button class=\"button\">ON</button></a></p>");
            } else {
              client.println("<p><a href=\"/Led1/off\"><button class=\"button button2\">OFF</button></a></p>");
            }
            if (stateLed2 == "off") {
              client.println("<p><a href=\"/Led2/on\"><button class=\"button\">ON</button></a></p>");
            } else {
              client.println("<p><a href=\"/Led2/off\"><button class=\"button button2\">OFF</button></a></p>");
            }

            client.println();
//            client.println("<style> body {font-size: 28px;} </style>");
            client.print("<br><br>Temperature:");
            errorCode = HTgetTemperature(&value);
            client.print(value);
            client.print(" °C");
            client.print("<br><br>Humidity:");
            errorCode = HTgetHumidity(&value);
            client.print(value);
            client.print(" %");
            client.println("</body></html>");


            // The HTTP response ends with another blank line
            client.println();
            // Break out of the while loop
            break;
          } 
          else {  // if you got a newline, then clear currentLine:
            currentLine = "";
          }
        } 
        else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }
      }
    }
     // Clear the header variable
    header = "";
    // close the connection:
    client.stop();
    Serial.println("Client Disconnected.");
  }
}

/*-----------------------------------------------------------------------------
 *  WiFi Scanner
 -----------------------------------------------------------------------------*/
void WlanScanner() {

    Serial.println("Scan start");
 
    // WiFi.scanNetworks will return the number of networks found.
    int n = WiFi.scanNetworks();
    Serial.println("Scan done");
    if (n == 0) {
        Serial.println("no networks found");
    } else {
        Serial.print(n);
        Serial.println(" networks found");
        Serial.println("Nr | SSID                             | RSSI | CH | Encryption");
        for (int i = 0; i < n; ++i) {
            // Print SSID and RSSI for each network found
            Serial.printf("%2d",i + 1);
            Serial.print(" | ");
            Serial.printf("%-32.32s", WiFi.SSID(i).c_str());
            Serial.print(" | ");
            Serial.printf("%4d", WiFi.RSSI(i));
            Serial.print(" | ");
            Serial.printf("%2d", WiFi.channel(i));
            Serial.print(" | ");
            switch (WiFi.encryptionType(i))
            {
            case WIFI_AUTH_OPEN:
                Serial.print("open");
                break;
            case WIFI_AUTH_WEP:
                Serial.print("WEP");
                break;
            case WIFI_AUTH_WPA_PSK:
                Serial.print("WPA");
                break;
            case WIFI_AUTH_WPA2_PSK:
                Serial.print("WPA2");
                break;
            case WIFI_AUTH_WPA_WPA2_PSK:
                Serial.print("WPA+WPA2");
                break;
            case WIFI_AUTH_WPA2_ENTERPRISE:
                Serial.print("WPA2-EAP");
                break;
            case WIFI_AUTH_WPA3_PSK:
                Serial.print("WPA3");
                break;
            case WIFI_AUTH_WPA2_WPA3_PSK:
                Serial.print("WPA2+WPA3");
                break;
            case WIFI_AUTH_WAPI_PSK:
                Serial.print("WAPI");
                break;
            default:
                Serial.print("unknown");
            }
            Serial.println();
            delay(10);
        }
    }
    Serial.println("");
 
    // Delete the scan result to free memory for code below.
    WiFi.scanDelete();
 
    // Wait a bit before scanning again.
    delay(5000);
}


