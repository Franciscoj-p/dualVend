#ifndef TIPOS_H
#define TIPOS_H

#include <Arduino.h>

// Pulsadores físicos del sistema (3 pulsadores obligatorios según especificación)
enum Boton {
  BOTON_NINGUNO = 0,
  BOTON_SIG_500,     // Botón 1 (Pin 6): Iniciar / Siguiente producto / +$500
  BOTON_OK_1000,     // Botón 2 (Pin 8): OK / Agregar / Ir a pagar / +$1000
  BOTON_CANCELAR,    // Botón 3 (Pin 5): Cancelar / Devolución de dinero

  // Alias para mantener compatibilidad entre módulos
  BOTON_ACCION = BOTON_OK_1000,
  BOTON_P1     = BOTON_SIG_500,
  BOTON_P2     = BOTON_OK_1000,
  BOTON_P3     = BOTON_OK_1000,
  BOTON_PEXT   = BOTON_CANCELAR
};

// Estados generales de la máquina de estados finitos (FSM en main.cpp)
enum Modo {
  MODO_BIENVENIDA,   // Pantalla de espera / reposo
  MODO_SELECCION,    // Módulo Selección: cliente navega y elige productos
  MODO_COBRO,        // Módulo Pagos: cliente ingresa dinero
  MODO_ENTREGA       // Módulo Dispensación: entrega física (Sólidos y Líquidos)
};

// Resultado que el módulo de Selección entrega al director (main.cpp)
enum ResultadoSeleccion {
  SELECCION_EN_CURSO,            // El usuario aún está navegando o eligiendo
  SELECCION_LISTO_IR_A_PAGOS,    // Confirmó su pedido y desea pagar
  SELECCION_CANCELADA            // El usuario canceló la selección
};

// Resultado que el módulo de Pagos entrega al director (main.cpp)
enum ResultadoPago {
  PAGO_EN_CURSO,     // Esperando que el usuario inserte dinero / acerque tarjeta
  PAGO_EXITOSO,      // Dinero cubierto por completo, listo para entregar
  PAGO_CANCELADO     // Cancelado o tiempo agotado, devolver saldo y reiniciar
};

#endif
