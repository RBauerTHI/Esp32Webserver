
// The gateway is the entry point to the WebSocket interface. 
// window.location.hostname gets the current page address (the web server IP address).
var gateway = `ws://${window.location.hostname}/ws`;
var websocket;

// Add an event listener that will call the onload function when the web page loads.
window.addEventListener('load', onload);

function onload(event) {
    initWebSocket();
}
// The getReadings() function sends a message getReadings to the server to get the current sensor 
// readings. Then, we must handle what happens when we receive that message on the server side (ESP32).
function getReadings(){
    websocket.send("getReadings");
}

// same as above, but for dateTime
function getDateTime(){
    websocket.send("getDateTime");
}



//The initWebSocket() function initializes a WebSocket connection on the gateway defined earlier. 
// We also assign several callback functions for when the WebSocket connection is opened, closed, 
// or when a message is received.
function initWebSocket() {
    console.log('Trying to open a WebSocket connection…');
    websocket = new WebSocket(gateway);
    websocket.onopen = onOpen;
    websocket.onclose = onClose;
    websocket.onmessage = onMessage;
}

// When websocket is established, call the getReadings() function
function onOpen(event) {
    console.log('Connection opened');
    document.getElementById('button').addEventListener('click', toggle);
    document.getElementById('button2').addEventListener('click', toggle);
    document.getElementById('duration').addEventListener('change', changeDuration);
    document.getElementById('spId').addEventListener('change', getSwitchPoint);
    document.getElementById('saveSettings').addEventListener('click', saveSwitchPointSettings);
    getReadings();
    getDateTime();
    getSwitchPoint();
  }

function getSwitchPoint() {
    const localSpId = document.getElementById("spId").value;
    const jsonSetpoint = JSON.stringify({changeSpId: localSpId});
    console.log("Changing setpoint to: ", jsonSetpoint);
    websocket.send(jsonSetpoint);
  }

function changeDuration() {
    const localduration = document.getElementById("duration").value;
    let[hours, mins, secs] = localduration.split(":");
    const jsonDuration = JSON.stringify({hours: hours, minutes: mins, seconds: secs});
    console.log("Changing duration to: ", jsonDuration);
    websocket.send(jsonDuration);
  }

function saveSwitchPointSettings() {
    const localSpId = document.getElementById("spId").value;
    const SpOnTime = document.getElementById("onTime").value;
    const SpOffTime = document.getElementById("offTime").value;
    const SpValveId = document.getElementById("valveId").value;
    const jsonSwitchPointSettings = JSON.stringify({spId: localSpId, onTime: SpOnTime, offTime: SpOffTime, valveId: SpValveId});
    console.log("Changing switchpoint settings to: ", jsonSwitchPointSettings);
    websocket.send(jsonSwitchPointSettings);
  }

function toggle(){
    websocket.send('toggle');
}

function onClose(event) {
    console.log('Connection closed');
    setTimeout(initWebSocket, 2000);
}

// Function that receives the message from the ESP32 with the readings
// The server sends the readings in JSON format, for example:
//{
//    temperature: 20;
//    humidity: 50;
//}
// The onMessage() function simply goes through all the key values (temperature, humidity,
// pressure) and places them in the corresponding places on the HTML page.
// The keys have the same name as the ids on the HTML page, which simplifies the function:
function onMessage(event) {
    console.log(event.data);
    var myObj = JSON.parse(event.data);
    var keys = Object.keys(myObj);

    for (var i = 0; i < keys.length; i++){
        var key = keys[i];
        if (key === "state") {
            if (myObj[key] == "1"){
                myObj[key] = "ON";
                document.getElementById('button2').checked=true;
            }else{
                myObj[key] = "OFF";
                 document.getElementById('button2').checked=false;
            }
        }
        if ((key === "onTime") || (key === "offTime") || (key === "valveId")) {
            document.getElementById(key).value = myObj[key];
        }
        document.getElementById(key).innerHTML = myObj[key];
    }
}