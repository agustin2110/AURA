#include "ldr_control.h"
#include <Arduino.h>
#include "config.h"
#include "state.h"
#include "ir_lampara.h"

// LDR conectado como divisor resistivo a 3.3V (NUNCA a 5V).
// Calibrar segun la posicion del LDR y la resistencia fija.
// En este montaje suponemos lectura ADC ALTA cuando hay MAS luz.
static const bool ADC_ALTO_ES_MAS_LUZ = true;
static const int ADC_OSCURO = 650;
static const int ADC_CLARO = 3300;
static const int PASOS_BRILLO = 8;
static const unsigned long INTERVALO_LDR_MS = 2500;
static const int HISTERESIS = 220;
static int brilloEstimado = -1;
static int ultimoADC = -1;
static unsigned long ultimoChequeo = 0;

void reiniciarBrilloAutomatico() { brilloEstimado = -1; }

void controlarBrilloAutomatico() {
  if (!lamparaEncendida) return;
  if (millis() - ultimoChequeo < INTERVALO_LDR_MS) return;
  ultimoChequeo = millis();
  int adc = analogRead(LDR_PIN);
  if (ultimoADC >= 0 && abs(adc - ultimoADC) < HISTERESIS) return;
  ultimoADC = adc;
  int lectura = ADC_ALTO_ES_MAS_LUZ ? adc : (4095 - adc);
  lectura = constrain(lectura, ADC_OSCURO, ADC_CLARO);
  int objetivo = map(lectura, ADC_OSCURO, ADC_CLARO, PASOS_BRILLO, 0);
  objetivo = constrain(objetivo, 0, PASOS_BRILLO);
  // No sabemos el nivel real de brillo del controlador IR al encender.
  // Se toma un nivel estimado y se ajusta gradualmente.
  if (brilloEstimado < 0) brilloEstimado = PASOS_BRILLO / 2;
  if (objetivo > brilloEstimado) { enviarIR(0x00F700FF); brilloEstimado++; }
  else if (objetivo < brilloEstimado) { enviarIR(0x00F7807F); brilloEstimado--; }
  Serial.printf("LDR=%d | brillo estimado=%d/%d\n", adc, brilloEstimado, PASOS_BRILLO);
}
