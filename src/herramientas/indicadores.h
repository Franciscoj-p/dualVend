#ifndef INDICADORES_H
#define INDICADORES_H

#include <Arduino.h>

// Inicializa el registro de desplazamiento 2x74HC595 y apaga todos los LEDs
void iniciarIndicadores();

// Enciende únicamente el LED del producto indicado (0..8) para indicar selección visual.
// Si indice < 0, apaga todos los LEDs de productos.
void iluminarProductoSeleccionado(int8_t indice);

// Parpadea el LED del producto indicado durante duracionMs para simular dispensación.
void animarDispensadoProducto(uint8_t indice, uint16_t duracionMs);

// Simula la devolución de monedas en denominaciones de $1000 y $500
// usando LEDs dedicados de distinto color y tonos diferenciados en el buzzer.
void mostrarDevolucionMonedas(uint32_t montoADevolver);

// Aplica una máscara de 11 bits directamente sobre los 11 LEDs (0x000..0x7FF).
void establecerMascaraLeds(uint16_t mascara);

#endif
