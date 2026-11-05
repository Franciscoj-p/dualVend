#ifndef TIPOS_H
#define TIPOS_H

#include <Arduino.h>

// Pulsadores físicos del sistema (simplificado a 2 botones físicos)
enum Boton {
  BOTON_NINGUNO = 0,
  BOTON_ACCION,      // Pulsador de Acción general (Pin 4): Iniciar / OK / Confirmar / +$500
  BOTON_CANCELAR,    // Pulsador de Cancelación (Pin 5): Abortar / Salir / Devolución de saldo

  // Alias para mantener compatibilidad
  BOTON_P1 = BOTON_ACCION,
  BOTON_P3 = BOTON_ACCION,
  BOTON_PEXT = BOTON_CANCELAR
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
