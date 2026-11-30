#ifndef ENTRADA_H
#define ENTRADA_H

#include <Arduino.h>
#include "../tipos.h"

// Configura los pines de los 3 pulsadores físicos (teclado reservado para I2C)
void iniciarEntradas();

// Lee si se presionó alguna tecla (stub listo para futuro expansor I2C en A4/A5)
// Devuelve: '\0' mientras no esté conectado el módulo de teclado I2C
char leerTeclado();

// Lee si se presionó algún pulsador con antirrebote
// Devuelve: BOTON_SIG_500, BOTON_OK_1000, BOTON_CANCELAR o BOTON_NINGUNO
Boton leerPulsador();

#endif

