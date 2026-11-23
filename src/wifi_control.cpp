#include "wifi_control.h"
#include <Arduino.h>
#include <WiFi.h>
#include "config.h"

// Conexion con limite de tiempo. No crea portal AP ni reinicia la placa.
void iniciarWiFi() {
  Serial.println("[WIFI] Iniciando conexion a red configurada...");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const unsigned long inicio = millis();
  const unsigned long timeoutMs = 15000;
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < timeoutMs) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WIFI] Conectado. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("[WIFI] Sin conexion. AURA continua sin WiFi y sin OTA.");
    Serial.println("[WIFI] No se llamara a ESP.restart().");
  }
}
