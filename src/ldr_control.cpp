#include "ldr_control.h"
#include <Arduino.h>
#include "config.h"
#include "state.h"
#include "ir_lampara.h"
#include "ui_cards.h"

// Divisor a 3.3 V. Una lectura ADC mayor representa menos luz.
namespace {
constexpr int ADC_CLARO = 650;
constexpr int ADC_OSCURO = 3300;
constexpr int RANGO_ADC = ADC_OSCURO - ADC_CLARO;
constexpr int HISTERESIS = 80;
constexpr unsigned long INTERVALO_LDR_MS = 2500;
constexpr uint32_t IR_SUBIR_BRILLO = 0x00F700FF;
constexpr uint32_t IR_BAJAR_BRILLO = 0x00F7807F;

bool automatico = true;
int brilloEstimado = PASOS_BRILLO / 2;
int objetivo = brilloEstimado;
int ultimoADC = -1;
unsigned long ultimoChequeo = 0;
bool muestrearAlEncender = true;
}

void reiniciarBrilloAutomatico() {
  brilloEstimado = PASOS_BRILLO / 2;
  ultimoADC = -1;
  muestrearAlEncender = true;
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
  bool lecturaActualizada = false;
  if (muestrearAlEncender || ahora - ultimoChequeo >= INTERVALO_LDR_MS) {
    muestrearAlEncender = false;
    ultimoChequeo = ahora;
    const int adc = analogRead(LDR_PIN);
    lecturaActualizada = diagnosticoLDR.setValue(adc);
    if (automatico && (ultimoADC < 0 || abs(adc - ultimoADC) >= HISTERESIS)) {
      ultimoADC = adc;
      const int lectura = constrain(adc, ADC_CLARO, ADC_OSCURO);
      objetivo = ((lectura - ADC_CLARO) * PASOS_BRILLO + RANGO_ADC / 2) / RANGO_ADC;
    }
  }

  if (brilloEstimado == objetivo) {
    if (lecturaActualizada) dashboard.sendUpdates();
    return;
  }

  const bool subir = objetivo > brilloEstimado;
  enviarIR(subir ? IR_SUBIR_BRILLO : IR_BAJAR_BRILLO);
  brilloEstimado += subir ? 1 : -1;
  if (automatico) controlBrillo.setValue(brilloEstimado);
  dashboard.sendUpdates();
}
