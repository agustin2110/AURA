#pragma once

#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <Adafruit_BMP280.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESPDash.h>

extern MD_Parola matriz;
extern Adafruit_BMP280 bmp;
extern IRsend irsend;
extern AsyncWebServer server;
extern ESPDash dashboard;
