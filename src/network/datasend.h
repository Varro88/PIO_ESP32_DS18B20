#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <HTTPClient.h>

void sendMeteoData(DynamicJsonDocument jsonData);
void sendStatus();
