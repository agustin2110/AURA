#include "ir_lampara.h"
#include "hardware.h"
#include "ui_cards.h"
#include "state.h"
#include "config.h"
#include "ldr_control.h"
#include <freertos/queue.h>

void enviarIR(uint32_t codigo) {
  irsend.sendNEC(codigo, 32);
  char detalle[24];
  snprintf(detalle, sizeof(detalle), "NEC 0x%08lX", static_cast<unsigned long>(codigo));
  diagnosticoIR.setValue(detalle);
  delay(100);
}

void encenderLampara(const char* origen) {
  digitalWrite(RELE_PIN, RELE_ON);
  delay(250); // dar tiempo a la lampara para energizarse
  enviarIR(0x00F7C03F);      // ON IR
  reiniciarBrilloAutomatico();

  lamparaEncendida = true;

  btnOn.setValue(true);
  btnOff.setValue(false);
  diagnosticoRele.setValue(dash::string("Encender (") + origen + ")");

  dashboard.sendUpdates();

  Serial.println("Lampara ENCENDIDA");
}

void apagarLampara(const char* origen) {
  enviarIR(0x00F740BF);      // OFF IR
  digitalWrite(RELE_PIN, RELE_OFF);
  reiniciarBrilloAutomatico();

  lamparaEncendida = false;

  btnOff.setValue(true);
  btnOn.setValue(false);
  diagnosticoRele.setValue(dash::string("Apagar (") + origen + ")");

  dashboard.sendUpdates();

  Serial.println("Lampara APAGADA");
}

namespace {
struct ModoLampara {
  dash::ToggleButtonCard* tarjeta;
  uint32_t codigo;
};

const ModoLampara modos[] = {
  {&btnR, 0x00F720DF}, {&btnG, 0x00F7A05F},
  {&btnB, 0x00F7609F}, {&btnW, 0x00F7E01F},
  {&btnFlash, 0x00F7D02F}, {&btnStrobe, 0x00F7F00F},
  {&btnFade, 0x00F7C837}, {&btnSmooth, 0x00F7E817},
};

enum class Accion { Encender, Apagar, Modo, Brillo, BrilloAuto, ProbarIR };
struct Comando {
  Accion accion;
  int valor;
};

QueueHandle_t comandos = nullptr;
constexpr unsigned long DURACION_PRUEBA_IR_MS = 3000;
constexpr unsigned long INTERVALO_PRUEBA_IR_MS = 137;
bool pruebaIRActiva = false;
unsigned long inicioPruebaIR = 0;
unsigned long ultimoPulsoIR = 0;

void atenderPruebaIR() {
  if (!pruebaIRActiva) return;

  const unsigned long ahora = millis();
  if (ahora - inicioPruebaIR >= DURACION_PRUEBA_IR_MS) {
    pruebaIRActiva = false;
    btnProbarIR.setValue(false);
    dashboard.sendUpdates();
    return;
  }

  if (ahora - ultimoPulsoIR >= INTERVALO_PRUEBA_IR_MS) {
    ultimoPulsoIR = ahora;
    // Rafaga de portadora sin datos, para verificar solo el emisor.
    irsend.enableIROut(38, 33);
    irsend.mark(12000);
    irsend.space(0);
  }
}

void encolar(Accion accion, int valor = 0) {
  const Comando comando{accion, valor};
  if (!comandos || xQueueSend(comandos, &comando, 0) != pdPASS) {
    Serial.println("[Lampara] No se pudo encolar el comando");
  }
}
}

void registrarCallbacksLampara() {
  comandos = xQueueCreate(16, sizeof(Comando));
  btnOn.setValue(false);
  btnOff.setValue(true);
  controlBrillo.setValue(PASOS_BRILLO / 2);
  btnBrilloAuto.setValue(true);
  diagnosticoIR.setValue("Sin comandos desde el arranque");
  btnProbarIR.setValue(false);

  btnOn.onChange([](bool state) { if (state) encolar(Accion::Encender); });
  btnOff.onChange([](bool state) { if (state) encolar(Accion::Apagar); });
  controlBrillo.onChange([](int nivel) { encolar(Accion::Brillo, nivel); });
  btnBrilloAuto.onChange([](bool state) { encolar(Accion::BrilloAuto, state); });
  btnProbarIR.onChange([](bool state) { if (state) encolar(Accion::ProbarIR); });

  for (size_t i = 0; i < sizeof(modos) / sizeof(modos[0]); ++i) {
    modos[i].tarjeta->setValue(false);
    modos[i].tarjeta->onChange([i](bool) {
      encolar(Accion::Modo, static_cast<int>(i));
    });
  }
}

void atenderComandosLampara() {
  atenderPruebaIR();

  Comando comando;
  if (!comandos || xQueueReceive(comandos, &comando, 0) != pdPASS) return;

  switch (comando.accion) {
    case Accion::Encender:
      encenderLampara("ESP-DASH");
      break;
    case Accion::Apagar:
      apagarLampara("ESP-DASH");
      break;
    case Accion::Modo: {
      const auto& elegido = modos[comando.valor];
      enviarIR(elegido.codigo);
      for (const auto& modo : modos) {
        if (modo.tarjeta == elegido.tarjeta) {
          modo.tarjeta->setValue(false);
          modo.tarjeta->setValue(true);
        } else {
          modo.tarjeta->setValue(false);
        }
      }
      dashboard.sendUpdates();
      break;
    }
    case Accion::Brillo:
      ajustarBrilloManual(comando.valor);
      break;
    case Accion::BrilloAuto:
      activarBrilloAutomatico(comando.valor != 0);
      break;
    case Accion::ProbarIR:
      inicioPruebaIR = millis();
      ultimoPulsoIR = inicioPruebaIR - INTERVALO_PRUEBA_IR_MS;
      pruebaIRActiva = true;
      btnProbarIR.setValue(true);
      dashboard.sendUpdates();
      break;
  }
}
