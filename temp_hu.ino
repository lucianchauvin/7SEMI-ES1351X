#include <Arduino.h>
#include <SensirionI2cSht4x.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "";
const char* password = "";

WebServer server(80);
SensirionI2cSht4x sensor;

static char errorMessage[64];
static int16_t error;

float temperature = 0.0;
float humidity = 0.0;

void handleHeat() {
    String body = server.arg("plain");

    bool isHighest = body.indexOf("\"Highest\"") >= 0;
    bool isLowest  = body.indexOf("\"Lowest\"")  >= 0;
    bool isLong    = body.indexOf("\"Long\"")    >= 0;
    bool isShort   = body.indexOf("\"Short\"")   >= 0;

    if ((!isHighest && !isLowest && body.indexOf("\"Medium\"") < 0) ||
        (!isLong && !isShort)) {
        server.send(400, "application/json",
                    "{ \"error\": \"Required: heat (Highest|Medium|Lowest), duration (Long|Short)\" }");
        return;
    }

    float heatTemp, heatHumidity;
    if (isHighest && isLong)
        error = sensor.activateHighestHeaterPowerLong(heatTemp, heatHumidity);
    else if (isHighest && isShort)
        error = sensor.activateHighestHeaterPowerShort(heatTemp, heatHumidity);
    else if (isLowest && isLong)
        error = sensor.activateLowestHeaterPowerLong(heatTemp, heatHumidity);
    else if (isLowest && isShort)
        error = sensor.activateLowestHeaterPowerShort(heatTemp, heatHumidity);
    else if (isLong)
        error = sensor.activateMediumHeaterPowerLong(heatTemp, heatHumidity);
    else
        error = sensor.activateMediumHeaterPowerShort(heatTemp, heatHumidity);

    if (error == 0) {
        String json = "{ \"temperature\": " + String((heatTemp * 1.8) + 32) +
                      ", \"humidity\": " + String(heatHumidity) + " }";
        server.send(200, "application/json", json);
    } else {
        server.send(500, "application/json", "{ \"error\": \"Heater command failed\" }");
    }
}

void handleRoot() {
    error = sensor.measureLowestPrecision(temperature, humidity);
    
    if (error == 0) {
        String json = "{ \"temperature\": " + String((temperature * 1.8) + 32) + 
                      ", \"humidity\": " + String(humidity) + " }";
        server.send(200, "application/json", json);
    } else {
        server.send(500, "application/json", "{ \"error\": \"Sensor read failed\" }");
    }
}

void setup() {
    Serial.begin(115200);
    
    Wire.begin(21, 22);
    sensor.begin(Wire, SHT40_I2C_ADDR_44);
    sensor.softReset();
    delay(10);

    WiFi.setHostname("BEACON");
    Serial.print("Connecting to ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("");
    Serial.println("WiFi connected.");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    server.on("/", handleRoot);
    server.on("/heat", handleHeat);
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
}
