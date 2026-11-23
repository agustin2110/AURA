#include "ota_control.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "config.h"

void iniciarOTA() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Serial.println("OTA: comenzando actualizacion");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA: actualizacion terminada");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total > 0) Serial.printf("OTA: %u%%\r", (progress * 100U) / total);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("\nOTA: error %u\n", error);
  });
  ArduinoOTA.begin();
  Serial.print("OTA disponible en: ");
  Serial.println(WiFi.localIP());
}

void atenderOTA() {
  if (WiFi.status() == WL_CONNECTED) ArduinoOTA.handle();
}
