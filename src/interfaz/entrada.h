#ifndef ENTRADA_H
#define ENTRADA_H

#include <Arduino.h>
#include "../tipos.h"

// Configura los 3 pulsadores físicos y el teclado matricial 4x4 por I2C (0x20)
void iniciarEntradas();

// Lee si se presionó una tecla en el teclado 4x4 I2C (0x20). Devuelve '\0' si no hay tecla nueva
char leerTeclado();

// Lee si se presionó algún pulsador con antirrebote
// Devuelve: BOTON_SIG_500, BOTON_OK_1000, BOTON_CANCELAR o BOTON_NINGUNO
Boton leerPulsador();

// Devuelve true mientras el botón físico de Cancelar (Pin 5) esté presionado
bool botonCancelarPresionado();

// Devuelve true mientras el botón físico 1 (Pin 6) o 2 (Pin 8) estén presionados
bool botonSigPresionado();
bool botonOkPresionado();

#endif

