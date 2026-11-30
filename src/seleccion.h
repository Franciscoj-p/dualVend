#ifndef SELECCION_H
#define SELECCION_H

#include <Arduino.h>
#include "tipos.h"

/**
 * ==============================================================================
 * MÓDULO DE SELECCIÓN DE PRODUCTOS (src/seleccion.h / seleccion.cpp)
 * ==============================================================================
 * Responsabilidad:
 * - Mostrar en el LCD 20x4 el catálogo de productos con precio y stock.
 * - Permitir navegar con B1 (Siguiente) / teclas A-B, o digitar código ("01".."09").
 * - Gestionar el carrito y preguntar si desea agregar otro producto o ir a pagar.
 *
 * Contrato con main.cpp:
 * - iniciarSeleccion(): Prepara el estado interno y la pantalla al entrar al modo.
 * - procesarSeleccion(boton, tecla): Se ejecuta en cada ciclo de loop() mientras
 *   modoActual == MODO_SELECCION y devuelve:
 *     - SELECCION_EN_CURSO: El cliente sigue navegando.
 *     - SELECCION_LISTO_IR_A_PAGOS: El cliente confirmó y pasa a Cobro.
 *     - SELECCION_CANCELADA: El cliente canceló la operación.
 * ==============================================================================
 */

// Inicializa el módulo de selección (cursor en producto 0, pantalla lista)
void iniciarSeleccion();

// Procesa un ciclo de selección con las entradas actuales
ResultadoSeleccion procesarSeleccion(Boton boton, char tecla);

#endif
