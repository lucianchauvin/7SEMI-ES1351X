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
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
}
