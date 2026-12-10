#ifndef SOLIDOS_H
#define SOLIDOS_H

#include <Arduino.h>

/**
 * ==============================================================================
 * MÓDULO DE SÓLIDOS / SNACKS (src/solidos.h / solidos.cpp)
 * ==============================================================================
 * Pines asignados para Sólidos: 11 (Motor 1 PWM), 9 (Motor 2 PWM), 13 (LED 1), A3 (LED 2), 12 (TRIG), 10 (ECHO).
 * Códigos de snacks en catálogo: "01".."02" motores DC, "03".."04" LEDs locales, "05".."06" LEDs 74HC595.
 *
 * Funciones que el resto del sistema espera:
 * - iniciarSolidos(): configura los pines de motores y sensores en setup().
 * - dispensarSolido(codigo, nombreProducto): activa la entrega del snack.
 *   Debe devolver true si entregó bien, o false si hubo atasco o falla.
 * ==============================================================================
 */

void iniciarSolidos();
bool dispensarSolido(const char* codigo, const char* nombreProducto);

#endif
