#include "entrada.h"
#include <Keypad.h>

// --- CONFIGURACIÓN DEL TECLADO MATRICIAL 4X4 ---
const byte FILAS = 4;
const byte COLUMNAS = 4;

char teclas[FILAS][COLUMNAS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte pinesFilas[FILAS] = {6, 7, 8, 9};
byte pinesColumnas[COLUMNAS] = {10, 11, 12, 13};

static Keypad teclado = Keypad(makeKeymap(teclas), pinesFilas, pinesColumnas, FILAS, COLUMNAS);

// --- CONFIGURACIÓN DE LOS 2 PULSADORES FÍSICOS ---
// Pines 2 y 3 liberados (Pin 3 asignado al Buzzer pasivo)
const uint8_t PIN_ACCION   = 4; // Botón Acción (Iniciar / OK / +$500)
const uint8_t PIN_CANCELAR = 5; // Botón Salir / Devolución

const uint8_t CANT_BOTONES = 2;
const uint8_t pinesBotones[CANT_BOTONES] = {PIN_ACCION, PIN_CANCELAR};
static uint8_t estadosEstables[CANT_BOTONES] = {HIGH, HIGH};
static uint8_t ultimasLecturas[CANT_BOTONES] = {HIGH, HIGH};
static unsigned long ultimoCambio[CANT_BOTONES] = {0, 0};

void iniciarEntradas() {
  for (uint8_t i = 0; i < CANT_BOTONES; i++) {
    pinMode(pinesBotones[i], INPUT_PULLUP);
    estadosEstables[i] = HIGH;
    ultimasLecturas[i] = HIGH;
    ultimoCambio[i] = 0;
  }
}

char leerTeclado() {
  char tecla = teclado.getKey();
  return (tecla) ? tecla : '\0';
}

Boton leerPulsador() {
  for (uint8_t idx = 0; idx < CANT_BOTONES; idx++) {
    uint8_t lectura = digitalRead(pinesBotones[idx]);
    
    if (lectura != ultimasLecturas[idx]) {
      ultimasLecturas[idx] = lectura;
      ultimoCambio[idx] = millis();
    }
    
    if ((millis() - ultimoCambio[idx] >= 35) && (estadosEstables[idx] != lectura)) {
      estadosEstables[idx] = lectura;
      if (lectura == LOW) {
        switch (idx) {
          case 0: return BOTON_ACCION;
          case 1: return BOTON_CANCELAR;
          default: return BOTON_NINGUNO;
        }
      }
    }
  }
  return BOTON_NINGUNO;
}
