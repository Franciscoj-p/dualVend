#include "entrada.h"
#include <Wire.h>

// --- CONFIGURACIÓN DEL TECLADO MATRICIAL 4X4 POR I2C (PCF8574) ---
// Cableado esperado en el expansor: Filas R1..R4 -> P0..P3, Columnas C1..C4 -> P4..P7
const uint8_t DIR_TECLADO_I2C = 0x20;
const uint8_t FILAS_TECLADO = 4;
const uint8_t COLS_TECLADO  = 4;

static const char teclas[FILAS_TECLADO][COLS_TECLADO] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

static bool tecladoI2CDisponible = false;
static char ultimaTeclaCruda = '\0';
static char teclaEstable = '\0';
static unsigned long ultimoCambioTecla = 0;

// --- CONFIGURACIÓN DE LOS 3 PULSADORES FÍSICOS (INPUT_PULLUP a GND) ---
// Pines 2, 4 y 7 reservados para Líquidos (Pin 4 = activación de dispensado).
// Pines A4 (SDA) y A5 (SCL) compartidos por el bus I2C (LCD 0x27 + Teclado 0x20).
// Pines 9, 10, 11, 12, 13 y A3 libres para actuadores y sensores de Sólidos.
const uint8_t PIN_BTN_SIG_500  = 6; // Botón 1: Iniciar / Siguiente producto / +$500
const uint8_t PIN_BTN_OK_1000  = 8; // Botón 2: OK / Agregar / Ir a pagar / +$1000
const uint8_t PIN_BTN_CANCELAR = 5; // Botón 3: Cancelar / Devolución de dinero

const uint8_t CANT_BOTONES = 3;
const uint8_t pinesBotones[CANT_BOTONES] = {
  PIN_BTN_SIG_500,
  PIN_BTN_OK_1000,
  PIN_BTN_CANCELAR
};
static uint8_t estadosEstables[CANT_BOTONES] = {HIGH, HIGH, HIGH};
static uint8_t ultimasLecturas[CANT_BOTONES] = {HIGH, HIGH, HIGH};
static unsigned long ultimoCambio[CANT_BOTONES] = {0, 0, 0};

static void escribirPCF8574(uint8_t valor) {
  Wire.beginTransmission(DIR_TECLADO_I2C);
  Wire.write(valor);
  Wire.endTransmission();
}

static void escanearBusI2C() {
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("[I2C] Dispositivo encontrado en 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
    }
  }
}

void iniciarEntradas() {
  for (uint8_t i = 0; i < CANT_BOTONES; i++) {
    pinMode(pinesBotones[i], INPUT_PULLUP);
    estadosEstables[i] = HIGH;
    ultimasLecturas[i] = HIGH;
    ultimoCambio[i] = 0;
  }

  Wire.begin();
  escanearBusI2C();

  Wire.beginTransmission(DIR_TECLADO_I2C);
  if (Wire.endTransmission() == 0) {
    tecladoI2CDisponible = true;
    escribirPCF8574(0xFF);
    Serial.println(F("[ENTRADA] Teclado I2C listo en 0x20"));
  } else {
    tecladoI2CDisponible = false;
    Serial.println(F("[ENTRADA] Teclado I2C no detectado en 0x20 (operando solo con botones)"));
  }

  ultimaTeclaCruda = '\0';
  teclaEstable = '\0';
  ultimoCambioTecla = 0;
}

static char escanearTeclaI2C() {
  char detectada = '\0';

  for (uint8_t r = 0; r < FILAS_TECLADO && detectada == '\0'; r++) {
    uint8_t mascara = 0xFF;
    bitClear(mascara, r);
    escribirPCF8574(mascara);

    if (Wire.requestFrom(DIR_TECLADO_I2C, (uint8_t)1) == 1 && Wire.available()) {
      uint8_t lectura = (uint8_t)Wire.read();
      for (uint8_t c = 0; c < COLS_TECLADO; c++) {
        if (bitRead(lectura, 4 + c) == 0) {
          detectada = teclas[r][c];
          break;
        }
      }
    }
  }

  escribirPCF8574(0xFF);
  return detectada;
}

char leerTeclado() {
  if (!tecladoI2CDisponible) {
    return '\0';
  }

  char teclaCruda = escanearTeclaI2C();
  if (teclaCruda != ultimaTeclaCruda) {
    ultimaTeclaCruda = teclaCruda;
    ultimoCambioTecla = millis();
  }

  if ((millis() - ultimoCambioTecla >= 35) && (teclaEstable != teclaCruda)) {
    char anterior = teclaEstable;
    teclaEstable = teclaCruda;
    if (anterior == '\0' && teclaEstable != '\0') {
      Serial.print(F("[TECLADO] Tecla: "));
      Serial.println(teclaEstable);
      return teclaEstable;
    }
  }

  return '\0';
}

Boton leerPulsador() {
  for (uint8_t idx = 0; idx < CANT_BOTONES; idx++) {
    uint8_t lectura = digitalRead(pinesBotones[idx]);

    if (lectura != ultimasLecturas[idx]) {
      ultimasLecturas[idx] = lectura;
      ultimoCambio[idx] = millis();
    }

    if ((millis() - ultimoCambio[idx] >= 35) && (estadosEstables[idx] != lectura)) {
      estadosEstables[idx] = lectura;
      if (lectura == LOW) {
        switch (idx) {
          case 0: return BOTON_SIG_500;
          case 1: return BOTON_OK_1000;
          case 2: return BOTON_CANCELAR;
          default: return BOTON_NINGUNO;
        }
      }
    }
  }
  return BOTON_NINGUNO;
}

bool botonCancelarPresionado() {
  return digitalRead(PIN_BTN_CANCELAR) == LOW;
}

bool botonSigPresionado() {
  return digitalRead(PIN_BTN_SIG_500) == LOW;
}

bool botonOkPresionado() {
  return digitalRead(PIN_BTN_OK_1000) == LOW;
}
