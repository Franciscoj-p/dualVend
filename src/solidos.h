#ifndef SOLIDOS_H
#define SOLIDOS_H

#include <Arduino.h>

/**
 * ==============================================================================
 * MÓDULO DE SÓLIDOS / SNACKS (src/solidos.h / solidos.cpp)
 * ==============================================================================
 * Pines asignados para Sólidos: 11 (Motor 1 PWM), 9 (Motor 2 PWM), 12 (TRIG), 10 (ECHO).
 * Códigos de snacks en catálogo: "01".."02" motores DC con HC-SR04, "03".."06" LEDs 74HC595 (SR1 Q2..Q5).
 *
 * Funciones que el resto del sistema espera:
 * - iniciarSolidos(): configura los pines de motores y sensores en setup().
 * - dispensarSolido(codigo, nombreProducto): activa la entrega del snack.
 *   Debe devolver true si entregó bien, o false si hubo atasco o falla.
 * ==============================================================================
 */

void iniciarSolidos();
bool dispensarSolido(const char* codigo, const char* nombreProducto);
void ejecutarModoPruebaMotores();

#endif
