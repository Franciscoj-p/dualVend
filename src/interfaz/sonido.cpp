#include "sonido.h"
#include <avr/pgmspace.h>
#include "entrada.h"
#include "indicadores.h"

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

void sonarDevolucion500() {
  tone(PIN_BUZZER, 987, 140); // B5
}

void sonarDevolucion1000() {
  tone(PIN_BUZZER, 1760, 160); // A6
}

// --- EASTER EGG OCULTO (*77#) ---
// Tema completo de Super Mario Bros (Overworld) guardado en Flash (PROGMEM)
#define N_E4  330
#define N_G4  392
#define N_GS4 415
#define N_A4  440
#define N_AS4 466
#define N_B4  494
#define N_C5  523
#define N_D5  587
#define N_DS5 622
#define N_E5  659
#define N_F5  698
#define N_FS5 740
#define N_G5  784
#define N_A5  880
#define N_C6  1047

static const uint16_t MELODIA_FREQ[] PROGMEM = {
  // Intro (11)
  N_E5, N_E5, 0, N_E5, 0, N_C5, N_E5, N_G5, 0, N_G4, 0,
  // Tema A - vuelta 1 (22)
  N_C5, 0, N_G4, 0, N_E4, 0, N_A4, N_B4, N_AS4, N_A4,
  N_G4, N_E5, N_G5, N_A5, N_F5, N_G5, 0, N_E5, N_C5, N_D5, N_B4, 0,
  // Tema A - vuelta 2 (22)
  N_C5, 0, N_G4, 0, N_E4, 0, N_A4, N_B4, N_AS4, N_A4,
  N_G4, N_E5, N_G5, N_A5, N_F5, N_G5, 0, N_E5, N_C5, N_D5, N_B4, 0,
  // Tema B - parte 1 (28)
  0, N_G5, N_FS5, N_F5, N_DS5, 0, N_E5, 0, N_GS4, N_A4, N_C5, 0, N_A4, N_C5, N_D5,
  0, N_G5, N_FS5, N_F5, N_DS5, 0, N_E5, 0, N_C6, 0, N_C6, N_C6, 0,
  // Tema B - parte 2 (21)
  0, N_G5, N_FS5, N_F5, N_DS5, 0, N_E5, 0, N_GS4, N_A4, N_C5, 0, N_A4, N_C5, N_D5,
  0, N_DS5, 0, N_D5, 0, N_C5
};

static const uint16_t MELODIA_DUR[] PROGMEM = {
  // Intro
  125, 125, 125, 125, 125, 125, 125, 250, 250, 250, 250,
  // Tema A - vuelta 1
  250, 125, 250, 125, 250, 125, 190, 190, 125, 250,
  170, 170, 170, 250, 125, 125, 125, 250, 125, 125, 250, 250,
  // Tema A - vuelta 2
  250, 125, 250, 125, 250, 125, 190, 190, 125, 250,
  170, 170, 170, 250, 125, 125, 125, 250, 125, 125, 250, 250,
  // Tema B - parte 1
  250, 125, 125, 125, 250, 125, 250, 125, 125, 125, 125, 125, 125, 125, 250,
  250, 125, 125, 125, 250, 125, 250, 125, 125, 125, 125, 250, 250,
  // Tema B - parte 2
  250, 125, 125, 125, 250, 125, 250, 125, 125, 125, 125, 125, 125, 125, 250,
  250, 250, 125, 250, 125, 500
};

static const uint8_t PASOS_EASTER_EGG = (uint8_t)(sizeof(MELODIA_FREQ) / sizeof(MELODIA_FREQ[0]));

// Máximo 3-4 LEDs activos por paso para mantener la corriente segura en los SN74HC595N
static const uint8_t TOTAL_PATRONES_LED = 12;
static const uint16_t PATRONES_LED[TOTAL_PATRONES_LED] PROGMEM = {
  0x0007, 0x0038, 0x01C0, 0x0600, 0x0155, 0x02AA,
  0x0603, 0x003C, 0x01C0, 0x0038, 0x0007, 0x0600
};

void ejecutarEasterEggLeds() {
  uint8_t idxPatron = 0;

  for (uint8_t i = 0; i < PASOS_EASTER_EGG; i++) {
    if (botonCancelarPresionado()) {
      break;
    }

    uint16_t freq = pgm_read_word(&MELODIA_FREQ[i]);
    uint16_t dur = pgm_read_word(&MELODIA_DUR[i]);

    if (freq > 0) {
      uint16_t patron = pgm_read_word(&PATRONES_LED[idxPatron]);
      establecerMascaraLeds(patron);
      idxPatron = (uint8_t)((idxPatron + 1) % TOTAL_PATRONES_LED);
      tone(PIN_BUZZER, freq, dur);
    } else {
      establecerMascaraLeds(0);
    }

    delay(dur + 25);
  }

  noTone(PIN_BUZZER);
  establecerMascaraLeds(0);
}

