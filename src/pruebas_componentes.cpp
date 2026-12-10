#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <SPI.h>
#include <Adafruit_BMP280.h>
#include <MD_Parola.h>
#include <IRsend.h>
#include "config.h"

namespace {
Adafruit_BMP280 sensor;
MD_Parola pantalla(HARDWARE_TYPE, MATRIX_CS_PIN, MAX_DEVICES);
IRsend emisor(IR_PIN);

char prueba = '\0';
unsigned long inicio = 0;
unsigned long ultimaMuestra = 0;

void mostrarMenu() {
  Serial.println("\nAURA - Pruebas individuales a 115200");
  Serial.println("b: BMP280     k: KY-032      i: Emisor IR");
  Serial.println("r: Rele       l: LDR         m: Matriz MAX7219");
  Serial.println("z: Buzzer     e: Encoder     x: Detener     ?: Menu");
  Serial.println("w: Probar WiFi");
}

void detenerPrueba() {
  if (prueba == 'r') digitalWrite(RELE_PIN, RELE_OFF);
  if (prueba == 'm') pantalla.displayClear();
  if (prueba == 'z') noTone(BUZZER_PIN);
  if (prueba == 'w') WiFi.mode(WIFI_OFF);
  prueba = '\0';
}

void iniciarPrueba(char comando) {
  switch (comando) {
    case '?': mostrarMenu(); return;
    case '\r': case '\n': return;
    case 'x': detenerPrueba(); Serial.println("Prueba detenida."); return;
  }

  detenerPrueba();
  switch (comando) {
    case 'b': {
      Wire.begin(BMP_SDA_PIN, BMP_SCL_PIN);
      Wire.setTimeOut(50);
      uint8_t direccion = 0x76;
      if (!sensor.begin(direccion)) {
        direccion = 0x77;
        if (!sensor.begin(direccion)) {
          Serial.println("BMP280 no detectado en 0x76 ni 0x77. Revisar 3.3 V, GND, SDA GPIO8 y SCL GPIO9.");
          return;
        }
      }
      Serial.printf("BMP280 detectado en 0x%02X. Una lectura por segundo.\n", direccion);
      break;
    }
    case 'k':
      pinMode(SENSOR_PROXIMIDAD_PIN, INPUT_PULLUP);
      Serial.println("KY-032 GPIO1. Acerca y retira la mano. LOW significa deteccion.");
      break;
    case 'i':
      emisor.begin();
      Serial.println("Emisor GPIO2. Mira el LED con la camara. Se envia NEC rojo cada 500 ms durante 5 s.");
      break;
    case 'r':
      pinMode(RELE_PIN, OUTPUT);
      digitalWrite(RELE_PIN, RELE_ON);
      Serial.println("Rele GPIO0 activado por 1 s. Probar con los contactos sin carga.");
      break;
    case 'l':
      analogReadResolution(12);
      Serial.printf("LDR GPIO%d. Ilumina y tapa el sensor para comparar el ADC.\n", LDR_PIN);
      break;
    case 'w':
      WiFi.mode(WIFI_STA);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      Serial.printf("Probando WiFi: %s\n", WIFI_SSID);
      break;
    case 'm':
      SPI.begin(MATRIX_CLK_PIN, -1, MATRIX_DIN_PIN, MATRIX_CS_PIN);
      pantalla.begin();
      pantalla.setIntensity(2);
      pantalla.displayText("AURA 1234", PA_CENTER, 90, 300, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      Serial.println("MAX7219. El texto debe verse derecho y desplazarse hacia la izquierda.");
      break;
    case 'z':
      tone(BUZZER_PIN, 1000, 500);
      Serial.println("Buzzer GPIO3: 1000 Hz por medio segundo.");
      break;
    case 'e':
      pinMode(ENCODER_DT_PIN, INPUT_PULLUP);
      pinMode(ENCODER_CLK_PIN, INPUT_PULLUP);
      pinMode(ENCODER_SW_PIN, INPUT_PULLUP);
      Serial.println("Encoder: gira despacio y presiona. El monitor indica cambios en los pines.");
      break;
    default:
      mostrarMenu();
      return;
  }
  prueba = comando;
  inicio = millis();
  ultimaMuestra = inicio - 1000;
}

void actualizarPrueba() {
  const unsigned long ahora = millis();
  if (prueba == 'w') {
    if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress()) {
      Serial.print("WiFi conectado. IP: ");
      Serial.println(WiFi.localIP());
      detenerPrueba();
    } else if (ahora - inicio >= 15000) {
      Serial.println("WiFi: no se obtuvo una IP en 15 s.");
      detenerPrueba();
    }
    return;
  }
  if (prueba == 'm') {
    if (pantalla.displayAnimate()) pantalla.displayReset();
    return;
  }
  if (prueba == 'r' || prueba == 'z') {
    if (ahora - inicio >= 1000) {
      detenerPrueba();
      Serial.println("Fin de la prueba.");
    }
    return;
  }
  if (prueba == 'i' && ahora - inicio >= 5000) {
    detenerPrueba();
    Serial.println("Fin de la prueba IR.");
    return;
  }
  if (prueba == 'e') {
    static int anterior = -1;
    const int dt = digitalRead(ENCODER_DT_PIN);
    const int clk = digitalRead(ENCODER_CLK_PIN);
    const int sw = digitalRead(ENCODER_SW_PIN);
    const int lectura = (dt << 2) | (clk << 1) | sw;
    if (lectura != anterior) {
      anterior = lectura;
      Serial.printf("DT=%d CLK=%d SW=%d\n", dt, clk, sw);
    }
    return;
  }

  const unsigned long intervalo = prueba == 'b' ? 1000 : 500;
  if (ahora - ultimaMuestra < intervalo) return;
  ultimaMuestra = ahora;

  switch (prueba) {
    case 'b': {
      const float temperatura = sensor.readTemperature();
      const float presion = sensor.readPressure() / 100.0f;
      if (isfinite(temperatura) && isfinite(presion) && presion > 0) {
        Serial.printf("Temperatura: %.1f C | Presion: %.1f hPa\n", temperatura, presion);
      } else {
        Serial.println("Lectura BMP280 invalida.");
      }
      break;
    }
    case 'k':
      Serial.println(digitalRead(SENSOR_PROXIMIDAD_PIN) == LOW ? "LOW: detecta" : "HIGH: libre");
      break;
    case 'i':
      emisor.sendNEC(0x00F720DF, 32);
      Serial.println("Enviado NEC 0x00F720DF por GPIO2.");
      break;
    case 'l':
      Serial.printf("ADC GPIO%d: %d / 4095\n", LDR_PIN, analogRead(LDR_PIN));
      break;
  }
}
}

void setup() {
  Serial.begin(115200);
  mostrarMenu();
}

void loop() {
  if (Serial.available()) iniciarPrueba(static_cast<char>(Serial.read()));
  actualizarPrueba();
  delay(2);
}
