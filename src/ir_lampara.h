#pragma once
#include <Arduino.h>

void enviarIR(uint32_t codigo);
void encenderLampara(const char* origen);
void apagarLampara(const char* origen);
void registrarCallbacksLampara();
void atenderComandosLampara();
