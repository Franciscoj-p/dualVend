#ifndef PANTALLA_H
#define PANTALLA_H

#include <Arduino.h>

// Inicializa la pantalla LCD 20x4 I2C
void iniciarPantalla();

// Escribe una línea específica (0..3) sin limpiar las demás líneas
void escribirLinea(uint8_t fila, const char* texto);
void escribirLinea(uint8_t fila, const __FlashStringHelper* texto);

// Muestra hasta 4 líneas de texto en la pantalla (máximo 20 caracteres por línea)
// Permite llamar con 2, 3 o 4 líneas gracias a los valores por defecto.
void mostrarLineas(const char* l1, const char* l2, const char* l3 = "", const char* l4 = "");
void mostrarLineas(const __FlashStringHelper* l1, const __FlashStringHelper* l2,
                   const __FlashStringHelper* l3 = nullptr, const __FlashStringHelper* l4 = nullptr);

// Limpia el contenido de la pantalla LCD
void limpiarPantalla();

// Muestra hasta 4 líneas y espera un tiempo determinado (en milisegundos)
void mostrarMensajeTemporal(const char* l1, const char* l2, unsigned int tiempoMs, const char* l3 = "", const char* l4 = "");
void mostrarMensajeTemporal(const __FlashStringHelper* l1, const __FlashStringHelper* l2, unsigned int tiempoMs,
                            const __FlashStringHelper* l3 = nullptr, const __FlashStringHelper* l4 = nullptr);

#endif
