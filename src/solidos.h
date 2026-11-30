#ifndef SOLIDOS_H
#define SOLIDOS_H

#include <Arduino.h>

/**
 * ==============================================================================
 * MÓDULO DE SÓLIDOS / SNACKS (src/solidos.h / solidos.cpp)
 * ==============================================================================
 * Pines libres disponibles para Sólidos: 9, 10, 11, 12, 13 y A3.
 * Códigos de snacks en catálogo: "01" a "06" (2 actuadores reales + 4 LED).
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
