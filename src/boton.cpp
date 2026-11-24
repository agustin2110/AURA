#include "boton.h"
#include "config.h"
#include "state.h"
#include "hardware.h"
#include "alarmas.h"
#include "recordatorios.h"
#include "ir_lampara.h"

void controlarSensorProximidad() {
  constexpr unsigned long DETECCION_ESTABLE_MS = 180;
  constexpr unsigned long LIBERACION_ESTABLE_MS = 450;
  constexpr unsigned long GESTO_LARGO_MS = 1200;

  enum class Estado { EsperandoZonaLibre, Armado, Detectando };
  static Estado estado = Estado::EsperandoZonaLibre;
  static bool ultimaDeteccion = digitalRead(SENSOR_PROXIMIDAD_PIN) == LOW;
  static unsigned long ultimoCambio = millis();
  static unsigned long inicioGesto = 0;

  const unsigned long ahora = millis();
  const bool detecta = digitalRead(SENSOR_PROXIMIDAD_PIN) == LOW;
  if (detecta != ultimaDeteccion) {
    ultimaDeteccion = detecta;
    ultimoCambio = ahora;
  }
  const unsigned long tiempoEstable = ahora - ultimoCambio;

  switch (estado) {
    case Estado::EsperandoZonaLibre:
      if (!detecta && tiempoEstable >= LIBERACION_ESTABLE_MS) {
        estado = Estado::Armado;
      }
      break;

    case Estado::Armado:
      if (detecta && tiempoEstable >= DETECCION_ESTABLE_MS) {
        inicioGesto = ultimoCambio;
        estado = Estado::Detectando;
      }
      break;

    case Estado::Detectando:
      if (detecta && ahora - inicioGesto >= GESTO_LARGO_MS) {
        estado = Estado::EsperandoZonaLibre;
        frenarTodasLasAlarmas();
        borrarRecordatorio();
        dashboard.sendUpdates();
      } else if (!detecta && tiempoEstable >= LIBERACION_ESTABLE_MS) {
        estado = Estado::Armado;
        if (lamparaEncendida) apagarLampara("sensor KY-032");
        else encenderLampara("sensor KY-032");
      }
      break;
  }
}
