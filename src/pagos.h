#ifndef PAGOS_H
#define PAGOS_H

#include <Arduino.h>
#include "tipos.h"

/**
 * ==============================================================================
 * MÓDULO DE PAGOS (src/pagos.h / pagos.cpp)
 * ==============================================================================
 * Responsabilidad:
 * - Controlar la pantalla LCD 20x4 mostrando el total y el saldo ingresado.
 * - Recibir monedas simuladas (+$500 / +$1000).
 * - Calcular y mostrar la devolución de cambio si aplica.
 *
 * Contrato con main.cpp:
 * - iniciarPago(montoTotal): Inicia un cobro con el total del carrito.
 * - procesarPago(boton, tecla): Se llama en loop() mientras modoActual == MODO_COBRO
 *   y devuelve PAGO_EN_CURSO, PAGO_EXITOSO o PAGO_CANCELADO.
 * ==============================================================================
 */

// Inicia la sesión de cobro con el total a pagar en pesos
void iniciarPago(uint32_t montoTotal);

// Procesa un ciclo de cobro y actualiza la pantalla LCD
ResultadoPago procesarPago(Boton boton, char tecla);

// Funciones de consulta y reinicio
uint32_t obtenerMontoTotalACobrar();
uint32_t obtenerSaldoIngresado();
void reiniciarSaldoPago();

#endif
