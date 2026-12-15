#include "indicadores.h"
#include "sonido.h"

// Pines de control para 2x 74HC595 en cascada (16 salidas LED en 3 pines del Arduino)
const uint8_t PIN_SR_DATA  = A0; // DS   (Pin 14 del 74HC595 #1)
const uint8_t PIN_SR_CLOCK = A1; // SHCP (Pin 11 de ambos 74HC595)
const uint8_t PIN_SR_LATCH = A2; // STCP (Pin 12 de ambos 74HC595)

// Mapa de bits en los 16 canales (SR1: bits 0..7, SR2: bits 8..15)
//   Bit 0 (SR1 Q0) -> "01" Galletas    (Sólido, MOTOR_1 pin 11)
//   Bit 1 (SR1 Q1) -> "02" Choclito    (Sólido, MOTOR_2 pin 9)
//   Bit 2 (SR1 Q2) -> "03" Chocolate   (Sólido simulado por LED)
//   Bit 3 (SR1 Q3) -> "04" Mani        (Sólido simulado por LED)
//   Bit 4 (SR1 Q4) -> "05" Torta       (Sólido simulado por LED)
//   Bit 5 (SR1 Q5) -> "06" Gomitas     (Sólido simulado por LED)
//   Bit 6 (SR1 Q6) -> "07" Agua        (Líquido, Bomba pin 7 + Caudalímetro pin 2)
//   Bit 7 (SR1 Q7) -> "08" ChocoCal    (Líquido, Bomba pin 7 + Caudalímetro pin 2)
//   Bit 8 (SR2 Q0) -> "09" Aromatica   (Líquido, Bomba pin 7 + Caudalímetro pin 2)
//   Bit 9 (SR2 Q1) -> Devolución $500  (Naranja)
//   Bit 10(SR2 Q2) -> Devolución $1000 (Rojo)
const uint8_t MAX_LEDS_PRODUCTO = 9;
static const uint8_t TOTAL_LEDS_PRODUCTO = 9;
static const uint8_t BIT_LED_PRODUCTO[TOTAL_LEDS_PRODUCTO] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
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
  if (indice >= 0 && indice < (int8_t)TOTAL_LEDS_PRODUCTO) {
    bitSet(estadoLeds, BIT_LED_PRODUCTO[indice]);
  }
  actualizarRegistro();
}

void animarDispensadoProducto(uint8_t indice, uint16_t duracionMs) {
  if (indice >= TOTAL_LEDS_PRODUCTO) return;

  uint8_t bitLed = BIT_LED_PRODUCTO[indice];
  const uint16_t pasoMs = 120;
  uint16_t transcurrido = 0;
  bool encendido = true;

  while (transcurrido < duracionMs) {
    if (encendido) {
      bitSet(estadoLeds, bitLed);
    } else {
      bitClear(estadoLeds, bitLed);
    }
    actualizarRegistro();
    delay(pasoMs);
    transcurrido += pasoMs;
    encendido = !encendido;
  }

  bitClear(estadoLeds, bitLed);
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
