#pragma once

#include <Arduino.h>
#include <MD_MAX72xx.h>

// ==========================
// WIFI FIJO Y OTA (SIN WIFIManager)
// ==========================
// Completar con los datos de tu red WiFi de 2.4 GHz.
static const char* WIFI_SSID = "iPhone";
static const char* WIFI_PASSWORD = "agus1235";
static const char* OTA_HOSTNAME = "aura-c3";
static const char* OTA_PASSWORD = "CAMBIAR_OTA_2026";

// ==========================
// PINES HARDWARE
// ==========================
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

// IMPORTANTE: intercambiamos GPIO4/GPIO5 respecto del pizarron.
// GPIO4 es ADC1 para LDR; GPIO5 se usa como reloj digital de la matriz.
#define MATRIX_DIN_PIN 6
#define MATRIX_CLK_PIN 5
#define MATRIX_CS_PIN 7
#define BMP_SDA_PIN 8
#define BMP_SCL_PIN 9
#define ENCODER_DT_PIN 10
#define ENCODER_CLK_PIN 20
#define ENCODER_SW_PIN 21
#define LDR_PIN 4
#define IR_PIN 2
#define BUZZER_PIN 3
#define BOTON_PIN 1
#define RELE_PIN 0

// Si tu modulo rele es activo en LOW, cambia estos valores:
#define RELE_ON HIGH
#define RELE_OFF LOW

// Boton con pull-down externo:
// sin presionar = LOW, presionado = HIGH
static const unsigned long TIEMPO_PULSACION_LARGA = 1200;

// Hora Argentina
static const char* NTP_SERVER = "pool.ntp.org";
static const long GMT_OFFSET_SEC = -3 * 3600;
static const int DAYLIGHT_OFFSET_SEC = 0;
