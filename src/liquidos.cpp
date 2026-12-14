#include "liquidos.h"
#include "interfaz/pantalla.h"
#include "interfaz/entrada.h"

static const float CANTIDAD_OBJETIVO_ML = 30.0f; // Objetivo en mililitros

static void escribirEncabezadoProductoLCD(const char* codigo, const char* nombreProducto) {
  char linea2[21];
  snprintf_P(linea2, sizeof(linea2), PSTR("[%s] %.15s"),
             codigo ? codigo : "--",
             nombreProducto ? nombreProducto : "Bebida");

  limpiarPantalla();
  escribirLinea(0, F("Sirviendo Bebida..."));
  escribirLinea(1, linea2);
}

static void actualizarProgresoLCD(uint16_t actualMl, uint16_t objetivoMl) {
  char linea[21];
  snprintf_P(linea, sizeof(linea), PSTR("Progreso: %3u/%3u ml"), actualMl, objetivoMl);
  escribirLinea(2, linea);
}

static void mostrarInicioLiquidoLCD(const char* codigo, const char* nombreProducto) {
  escribirEncabezadoProductoLCD(codigo, nombreProducto);
  actualizarProgresoLCD(0, (uint16_t)CANTIDAD_OBJETIVO_ML);
  escribirLinea(3, F("B3: Parada emerg."));
}

#ifdef SIMULAR_LIQUIDOS

void iniciarLiquidos() {
  Serial.print(F("[LIQUIDOS][SIM] Modo simulacion activo ("));
  Serial.print(CANTIDAD_OBJETIVO_ML, 1);
  Serial.println(F(" ml virtuales)"));
}

bool dispensarLiquido(const char* codigo, const char* nombreProducto) {
  Serial.print(F("[LIQUIDOS][SIM] Sirviendo ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Bebida");

  mostrarInicioLiquidoLCD(codigo, nombreProducto);

  const uint16_t objetivo = (uint16_t)CANTIDAD_OBJETIVO_ML;
  const uint16_t paso = (objetivo >= 50) ? 50 : 5;
  for (uint16_t ml = paso; ml <= objetivo; ml += paso) {
    delay(250);
    if (botonCancelarPresionado()) {
      Serial.println(F("[LIQUIDOS][SIM] Parada de emergencia por usuario (B3)."));
      return false;
    }
    actualizarProgresoLCD(ml, objetivo);
    Serial.print(F("[LIQUIDOS][SIM] Progreso: "));
    Serial.print(ml);
    Serial.print(F(" / "));
    Serial.print(objetivo);
    Serial.println(F(" ml"));
  }

  return true;
}

#else

// Pines reservados para el módulo de Líquidos
static const uint8_t PIN_SENSOR_FLUJO = 2; // Pin D2 (INT0) -> caudalímetro
static const uint8_t PIN_SENAL_INICIO = 4; // Pin D4 -> señal de inicio (INPUT_PULLUP, activo LOW)
static const uint8_t PIN_RELE         = 7; // Pin D7 -> IN1 módulo relés (LOW = encendido)

// Parámetros de calibración y seguridad (fuente de verdad: Dis_Liq_A_copy.ino)
static const float FACTOR_CALIBRACION           = 5.88f;  // Pulsos por mililitro
static const unsigned long TIEMPO_MAX_SIN_FLUJO = 5000UL; // 5 s sin flujo -> apagado seguro

static volatile unsigned long contadorPulsos = 0;
static bool esperandoLiberarSenal = false;

static void contarPulso() {
  contadorPulsos++;
}

static void detenerDosificacion() {
  digitalWrite(PIN_RELE, HIGH); // Apaga el relé K1 inmediatamente
  esperandoLiberarSenal = true; // Obliga a soltar la señal antes del próximo ciclo
}

static bool esperarSenalInicio(const char* codigo, const char* nombreProducto) {
  escribirEncabezadoProductoLCD(codigo, nombreProducto);
  escribirLinea(2, esperandoLiberarSenal ? F("Suelte senal D4...") : F("Esperando inicio D4"));
  escribirLinea(3, F("B3: Cancelar"));
  Serial.println(F("[LIQUIDOS] Esperando senal de inicio (Pin D4 LOW)..."));

  while (true) {
    if (botonCancelarPresionado()) {
      Serial.println(F("[LIQUIDOS] Cancelado por usuario (B3) esperando senal D4."));
      return false;
    }

    bool estadoSenal = digitalRead(PIN_SENAL_INICIO);

    if (esperandoLiberarSenal) {
      if (estadoSenal == HIGH) {
        esperandoLiberarSenal = false;
        escribirLinea(2, F("Esperando inicio D4"));
        Serial.println(F("[LIQUIDOS] Listo para una nueva dosificacion."));
      }
      delay(10);
      continue;
    }

    if (estadoSenal == LOW) {
      delay(50); // Pequeño filtro antirrebote (debounce)
      if (digitalRead(PIN_SENAL_INICIO) == LOW) {
        return true;
      }
    }

    delay(10);
  }
}

void iniciarLiquidos() {
  // Asegura que el relé inicie apagado (HIGH) antes de habilitar salida
  digitalWrite(PIN_RELE, HIGH);
  pinMode(PIN_RELE, OUTPUT);

  pinMode(PIN_SENAL_INICIO, INPUT_PULLUP);
  pinMode(PIN_SENSOR_FLUJO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR_FLUJO), contarPulso, RISING);

  Serial.print(F("[LIQUIDOS] Sistema de dosificacion listo. Objetivo: "));
  Serial.print(CANTIDAD_OBJETIVO_ML, 1);
  Serial.println(F(" ml"));
}

bool dispensarLiquido(const char* codigo, const char* nombreProducto) {
  if (!esperarSenalInicio(codigo, nombreProducto)) {
    return false;
  }

  noInterrupts();
  contadorPulsos = 0;
  interrupts();

  unsigned long pulsosAnteriores = 0;
  unsigned long ultimoTiempoFlujo = millis();
  unsigned long ultimoReporte = 0;

  Serial.print(F("[LIQUIDOS] Iniciando bomba para ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Bebida");

  mostrarInicioLiquidoLCD(codigo, nombreProducto);

  digitalWrite(PIN_RELE, LOW); // Activa el relé K1 (LOW trigger)

  while (true) {
    // Parada de emergencia con botón Cancelar (Pin 5)
    if (botonCancelarPresionado()) {
      detenerDosificacion();
      Serial.println(F("[LIQUIDOS] Parada de emergencia por usuario (B3)."));
      return false;
    }

    // Lectura atómica del contador de pulsos
    noInterrupts();
    unsigned long pulsosActuales = contadorPulsos;
    interrupts();

    float volumenActual_ml = (float)pulsosActuales / FACTOR_CALIBRACION;

    // Verificar si sigue entrando flujo
    if (pulsosActuales > pulsosAnteriores) {
      pulsosAnteriores = pulsosActuales;
      ultimoTiempoFlujo = millis();
    }

    // Seguridad: apagar si pasan 5 s sin pulsos (tanque vacío o manguera tapada)
    if (millis() - ultimoTiempoFlujo >= TIEMPO_MAX_SIN_FLUJO) {
      detenerDosificacion();
      Serial.println(F("[LIQUIDOS][ALERTA] Bomba detenida por seguridad: No se detecta flujo."));
      return false;
    }

    // Verificar si se alcanzó el volumen objetivo
    if (volumenActual_ml >= CANTIDAD_OBJETIVO_ML) {
      detenerDosificacion();
      actualizarProgresoLCD((uint16_t)CANTIDAD_OBJETIVO_ML, (uint16_t)CANTIDAD_OBJETIVO_ML);
      Serial.print(F("[LIQUIDOS][COMPLETADO] Volumen: "));
      Serial.print(volumenActual_ml, 1);
      Serial.print(F(" ml (Pulsos: "));
      Serial.print(pulsosActuales);
      Serial.println(')');
      return true;
    }

    // Reportar progreso cada 250 ms sin limpiar toda la pantalla
    if (millis() - ultimoReporte >= 250UL) {
      ultimoReporte = millis();
      actualizarProgresoLCD((uint16_t)volumenActual_ml, (uint16_t)CANTIDAD_OBJETIVO_ML);
      Serial.print(F("[LIQUIDOS] Dispensando: "));
      Serial.print(volumenActual_ml, 1);
      Serial.print(F(" / "));
      Serial.print(CANTIDAD_OBJETIVO_ML, 1);
      Serial.println(F(" ml"));
    }
  }
}

#endif
