#ifndef LIQUIDOS_H
#define LIQUIDOS_H

#include <Arduino.h>

/**
 * ==============================================================================
 * MÓDULO DE LÍQUIDOS / BEBIDAS (src/liquidos.h / liquidos.cpp)
 * ==============================================================================
 * Pines activos para Líquidos:
 * - Pin 2 (INT0): pulsos del caudalímetro.
 * - Pin 7: relé de la bomba (activo en LOW).
 * (Pin 4 libre: solo se usaba para disparo manual en pruebas standalone).
 *
 * Códigos de bebidas en catálogo: "07" (Cafe), "08" (ChocoCal), "09" (Aromatica).
 *
 * Funciones que el resto del sistema espera:
 * - iniciarLiquidos(): configura los pines 2 y 7 en setup().
 * - dispensarLiquido(codigo, nombreProducto): sirve la bebida solicitada.
 *   Debe devolver true si sirvió bien, o false si faltó líquido o falló el sensor.
 * ==============================================================================
 */

void iniciarLiquidos();
bool dispensarLiquido(const char* codigo, const char* nombreProducto);
void ejecutarModoPruebaLiquidos();

#endif
