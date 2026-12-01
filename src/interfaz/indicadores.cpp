#include "indicadores.h"
#include "sonido.h"

// Pines de control para 2x 74HC595 en cascada (16 salidas LED en 3 pines del Arduino)
const uint8_t PIN_SR_DATA  = A0; // DS   (Pin 14 del 74HC595 #1)
const uint8_t PIN_SR_CLOCK = A1; // SHCP (Pin 11 de ambos 74HC595)
const uint8_t PIN_SR_LATCH = A2; // STCP (Pin 12 de ambos 74HC595)

// Mapa de bits en los 16 canales (SR1: bits 0..7, SR2: bits 8..15)
// Bits 0..5 -> 6 productos sólidos ("01".."06")
// Bits 6..8 -> 3 bebidas calientes ("07".."09")
const uint8_t MAX_LEDS_PRODUCTO = 9;
const uint8_t BIT_DEVOLUCION_500  = 9;  // SR2 Q1
const uint8_t BIT_DEVOLUCION_1000 = 10; // SR2 Q2

static uint16_t estadoLeds = 0;

static void actualizarRegistro() {
  digitalWrite(PIN_SR_LATCH, LOW);
  shiftOut(PIN_SR_DATA, PIN_SR_CLOCK, MSBFIRST, (uint8_t)(estadoLeds >> 8));
  shiftOut(PIN_SR_DATA, PIN_SR_CLOCK, MSBFIRST, (uint8_t)(estadoLeds & 0xFF));
  digitalWrite(PIN_SR_LATCH, HIGH);
}

void iniciarIndicadores() {
  pinMode(PIN_SR_DATA, OUTPUT);
  pinMode(PIN_SR_CLOCK, OUTPUT);
  pinMode(PIN_SR_LATCH, OUTPUT);
  estadoLeds = 0;
  actualizarRegistro();
}

void iluminarProductoSeleccionado(int8_t indice) {
  // Limpia únicamente los bits de productos (0..8)
  for (uint8_t i = 0; i < MAX_LEDS_PRODUCTO; i++) {
    bitClear(estadoLeds, i);
  }
  if (indice >= 0 && indice < (int8_t)MAX_LEDS_PRODUCTO) {
    bitSet(estadoLeds, (uint8_t)indice);
  }
  actualizarRegistro();
}

void animarDispensadoProducto(uint8_t indice, uint16_t duracionMs) {
  if (indice >= MAX_LEDS_PRODUCTO) return;

  const uint16_t pasoMs = 120;
  uint16_t transcurrido = 0;
  bool encendido = true;

  while (transcurrido < duracionMs) {
    if (encendido) {
      bitSet(estadoLeds, indice);
    } else {
      bitClear(estadoLeds, indice);
    }
    actualizarRegistro();
    delay(pasoMs);
    transcurrido += pasoMs;
    encendido = !encendido;
  }

  bitClear(estadoLeds, indice);
  actualizarRegistro();
}

static void pulsarLedMoneda(uint8_t bitLed, bool esMil) {
  bitSet(estadoLeds, bitLed);
  actualizarRegistro();
  if (esMil) {
    sonarDevolucion1000();
  } else {
    sonarDevolucion500();
  }
  delay(320);

  bitClear(estadoLeds, bitLed);
  actualizarRegistro();
  delay(180);
}

void mostrarDevolucionMonedas(uint32_t montoADevolver) {
  if (montoADevolver == 0) return;

  uint32_t monedas1000 = montoADevolver / 1000UL;
  uint32_t resto = montoADevolver % 1000UL;
  uint32_t monedas500 = resto / 500UL;

  Serial.print(F("[INDICADORES] Devolviendo $"));
  Serial.print(montoADevolver);
  Serial.print(F(" -> $1000 x "));
  Serial.print(monedas1000);
  Serial.print(F(", $500 x "));
  Serial.println(monedas500);

  for (uint32_t i = 0; i < monedas1000; i++) {
    pulsarLedMoneda(BIT_DEVOLUCION_1000, true);
  }
  for (uint32_t i = 0; i < monedas500; i++) {
    pulsarLedMoneda(BIT_DEVOLUCION_500, false);
  }
}

void establecerMascaraLeds(uint16_t mascara) {
  estadoLeds = (mascara & 0x07FFU);
  actualizarRegistro();
}
