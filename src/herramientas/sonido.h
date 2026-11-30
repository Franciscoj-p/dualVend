#ifndef SONIDO_H
#define SONIDO_H

#include <Arduino.h>

// Inicializa el pin del buzzer pasivo
void iniciarSonido();

// Sonido sutil al presionar cualquier tecla o botón
void sonarClick();

// Tono doble ascendente para confirmación o acción exitosa
void sonarAceptado();

// Tono grave para advertencia, sin stock o cancelación
void sonarError();

// Sonido metálico para simular entrada de moneda (+500)
void sonarMoneda();

// Melodía corta para entrega / despacho de producto
void sonarEntrega();

// Tonos diferenciados para devolución de monedas ($500 y $1000)
void sonarDevolucion500();
void sonarDevolucion1000();

// Easter egg oculto: reproduce melodía sincronizada con los LEDs
void ejecutarEasterEggLeds();

#endif

