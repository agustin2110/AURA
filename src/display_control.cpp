#include "display_control.h"
#include <math.h>
#include <time.h>
#include "state.h"
#include "hardware.h"
#include "ui_cards.h"
#include "alarmas.h"

namespace {
char mensajeIP[sizeof("IP 255.255.255.255")];
unsigned int pasadasIP = 0;
bool desplazamientoActivo = false;
}

void mostrarIPEnDisplay(const char* ip) {
  desplazamientoActivo = false;
  snprintf(mensajeIP, sizeof(mensajeIP), "IP %s", ip);
  matriz.displayClear();
  matriz.displayText(mensajeIP, PA_CENTER, 110, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  pasadasIP = 3;
}

void registrarCallbacksDisplay() {
  btnMostrarFecha.onChange([](bool state) {
    mostrarFechaActiva = state;
    btnMostrarFecha.setValue(state);
    dashboard.sendUpdates();
  });

  btnMostrarTemperatura.onChange([](bool state) {
    mostrarTemperaturaActiva = state;
    btnMostrarTemperatura.setValue(state);
    dashboard.sendUpdates();
  });

  btnMostrarPresion.onChange([](bool state) {
    mostrarPresionActiva = state;
    btnMostrarPresion.setValue(state);
    dashboard.sendUpdates();
  });

  btnMostrarExtrasAhora.onChange([](bool state) {
    mostrarExtrasAhora = true;
    ultimoExtraDisplay = millis();

    btnMostrarExtrasAhora.setValue(false);
    dashboard.sendUpdates();
  });
}

void cargarValoresInicialesDisplay() {
  btnMostrarFecha.setValue(mostrarFechaActiva);
  btnMostrarTemperatura.setValue(mostrarTemperaturaActiva);
  btnMostrarPresion.setValue(mostrarPresionActiva);
  btnMostrarExtrasAhora.setValue(false);
}

void actualizarDisplay(bool bmpDisponible) {
  struct tm timeinfo;

  time_t epoch = time(nullptr);
  bool horaOk = epoch > 1700000000;
  if (horaOk) localtime_r(&epoch, &timeinfo);

  if (horaOk) {
    controlarAlarmas(timeinfo);
  }

  if (pasadasIP > 0) {
    if (matriz.displayAnimate() && --pasadasIP > 0) {
      matriz.displayReset();
    }
    delay(2);
    return;
  }

  if (recordatorioActivo) {
    desplazamientoActivo = false;
    matriz.displayClear();
    matriz.setTextAlignment(PA_CENTER);
    matriz.print(fraseRecordatorio);
    delay(25);
    return;
  }

  if (desplazamientoActivo) {
    desplazamientoActivo = !matriz.displayAnimate();
    delay(2);
    return;
  }

  bool usarScroll = false;

  if (!horaOk) {
    sprintf(mensaje, "Hora no disponible");
    usarScroll = true;
  } else {
    unsigned long ahora = millis();

    bool mostrarExtras = false;

    if (ahora - ultimoExtraDisplay >= (unsigned long)intervaloDatosExtra * 1000UL) {
      mostrarExtras = true;
      ultimoExtraDisplay = ahora;
    }

    if (mostrarExtrasAhora) {
      mostrarExtras = true;
      mostrarExtrasAhora = false;
      ultimoExtraDisplay = ahora;
    }

    strcpy(mensaje, "");

    sprintf(
      mensaje + strlen(mensaje),
      "%02d:%02d",
      timeinfo.tm_hour,
      timeinfo.tm_min
    );

    if (mostrarExtras) {
      if (mostrarFechaActiva) {
        sprintf(
          mensaje + strlen(mensaje),
          "  %02d/%02d/%04d",
          timeinfo.tm_mday,
          timeinfo.tm_mon + 1,
          timeinfo.tm_year + 1900
        );
        usarScroll = true;
      }

      if (mostrarTemperaturaActiva || mostrarPresionActiva) {
        const float temperatura = bmpDisponible ? bmp.readTemperature() : NAN;
        const float presion = bmpDisponible ? bmp.readPressure() / 100.0f : NAN;
        if (!isfinite(temperatura) || !isfinite(presion) || presion <= 0.0f) {
          strcat(mensaje, "  BMP280 no disponible");
          if (bmpDisponible) {
            Serial.printf("[BMP280] Lectura invalida: %.1f C, %.0f hPa\n", temperatura, presion);
            if (diagnosticoBMP.setValue("Lectura invalida")) dashboard.sendUpdates();
          }
        } else {
          char detalleBMP[48];
          snprintf(detalleBMP, sizeof(detalleBMP), "%.1f C / %.0f hPa", temperatura, presion);
          if (diagnosticoBMP.setValue(detalleBMP)) dashboard.sendUpdates();
          if (mostrarTemperaturaActiva) {
            sprintf(mensaje + strlen(mensaje), "  Temp %.1f C", temperatura);
          }
          if (mostrarPresionActiva) {
            sprintf(mensaje + strlen(mensaje), "  Presion %.0f hPa", presion);
          }
        }
        usarScroll = true;
      }
    }
  }

  matriz.displayClear();

  if (usarScroll) {
    matriz.displayText(
      mensaje,
      PA_CENTER,
      80,
      1000,
      PA_SCROLL_LEFT,
      PA_SCROLL_LEFT
    );

    desplazamientoActivo = true;
  } else {
    matriz.setTextAlignment(PA_CENTER);
    matriz.print(mensaje);
    delay(25);
  }
}
