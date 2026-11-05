#include "sonido.h"

const uint8_t PIN_BUZZER = 3;

void iniciarSonido() {
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);
}

void sonarClick() {
  tone(PIN_BUZZER, 2400, 15);
}

void sonarAceptado() {
  tone(PIN_BUZZER, 1800, 60);
  delay(70);
  tone(PIN_BUZZER, 2600, 100);
}

void sonarError() {
  tone(PIN_BUZZER, 350, 160);
}

void sonarMoneda() {
  tone(PIN_BUZZER, 2000, 30);
  delay(40);
  tone(PIN_BUZZER, 3000, 50);
}

void sonarEntrega() {
  tone(PIN_BUZZER, 1318, 90); // E6
  delay(100);
  tone(PIN_BUZZER, 1567, 90); // G6
  delay(100);
  tone(PIN_BUZZER, 2093, 140); // C7
}

