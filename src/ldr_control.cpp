#include "ldr_control.h"
#include <Arduino.h>
#include "config.h"
#include "state.h"
#include "ir_lampara.h"
#include "ui_cards.h"

// Divisor a 3.3 V. Una lectura ADC mayor representa mas luz.
namespace {
constexpr int ADC_OSCURO = 650;
constexpr int ADC_CLARO = 3300;
constexpr int HISTERESIS = 220;
constexpr unsigned long INTERVALO_LDR_MS = 2500;
constexpr uint32_t IR_SUBIR_BRILLO = 0x00F700FF;
constexpr uint32_t IR_BAJAR_BRILLO = 0x00F7807F;

bool automatico = true;
int brilloEstimado = PASOS_BRILLO / 2;
int objetivo = brilloEstimado;
int ultimoADC = -1;
unsigned long ultimoChequeo = 0;
}

void reiniciarBrilloAutomatico() {
  brilloEstimado = PASOS_BRILLO / 2;
  ultimoADC = -1;
  if (automatico) {
    objetivo = brilloEstimado;
    controlBrillo.setValue(brilloEstimado);
  }
}

void ajustarBrilloManual(int nivel) {
  automatico = false;
  objetivo = constrain(nivel, 0, PASOS_BRILLO);
  btnBrilloAuto.setValue(false);
  controlBrillo.setValue(objetivo);
  dashboard.sendUpdates();
}

void activarBrilloAutomatico(bool activo) {
  automatico = activo;
  objetivo = brilloEstimado;
  ultimoADC = -1;
  btnBrilloAuto.setValue(automatico);
  controlBrillo.setValue(objetivo);
  dashboard.sendUpdates();
}

void controlarBrilloAutomatico() {
  if (!lamparaEncendida) return;

  const unsigned long ahora = millis();
  if (automatico && (ultimoADC < 0 || ahora - ultimoChequeo >= INTERVALO_LDR_MS)) {
    ultimoChequeo = ahora;
    const int adc = analogRead(LDR_PIN);
    if (ultimoADC < 0 || abs(adc - ultimoADC) >= HISTERESIS) {
      ultimoADC = adc;
      const int lectura = constrain(adc, ADC_OSCURO, ADC_CLARO);
      objetivo = map(lectura, ADC_OSCURO, ADC_CLARO, PASOS_BRILLO, 0);
    }
  }

  if (brilloEstimado == objetivo) return;

  const bool subir = objetivo > brilloEstimado;
  enviarIR(subir ? IR_SUBIR_BRILLO : IR_BAJAR_BRILLO);
  brilloEstimado += subir ? 1 : -1;
  if (automatico) controlBrillo.setValue(brilloEstimado);
  dashboard.sendUpdates();
}
