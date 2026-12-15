#include "liquidos.h"
#include "interfaz/pantalla.h"
#include "interfaz/entrada.h"

static const float CANTIDAD_OBJETIVO_ML = 10.0f; // Objetivo en mililitros

static void actualizarProgresoLCD(uint16_t actualMl, uint16_t objetivoMl) {
  char linea[21];
  snprintf_P(linea, sizeof(linea), PSTR("Progreso: %3u/%3u ml"), actualMl, objetivoMl);
  escribirLinea(2, linea);
}

static void mostrarInicioLiquidoLCD(const char* codigo, const char* nombreProducto) {
  char linea2[21];
  snprintf_P(linea2, sizeof(linea2), PSTR("[%s] %.15s"),
             codigo ? codigo : "--",
             nombreProducto ? nombreProducto : "Bebida");

  limpiarPantalla();
  escribirLinea(0, F("Sirviendo Bebida..."));
  escribirLinea(1, linea2);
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

void ejecutarModoPruebaLiquidos() {
  Serial.println(F("[LIQUIDOS][SIM] Modo prueba liquidos (*88#)"));
  limpiarPantalla();
  escribirLinea(0, F("PRUEBA LIQUIDOS(SIM)"));
  escribirLinea(1, F("Sin hardware real   "));
  escribirLinea(3, F("B3: Salir           "));
  while (!botonCancelarPresionado()) {
    delay(20);
  }
  while (botonCancelarPresionado()) {
    delay(20);
  }
}

#else

#include "interfaz/indicadores.h"

// Pines reservados para el módulo de Líquidos
static const uint8_t PIN_SENSOR_FLUJO = 2; // Pin D2 (INT0) -> caudalímetro
static const uint8_t PIN_RELE         = 7; // Pin D7 -> IN1 módulo relés (LOW = encendido)

// Parámetros de calibración y seguridad (fuente de verdad: Dis_Liq_A_copy.ino)
static const float FACTOR_CALIBRACION           = 0.9f;   // Pulsos por mililitro
static const unsigned long TIEMPO_MAX_SIN_FLUJO = 5000UL; // 5 s sin flujo -> apagado seguro

static volatile unsigned long contadorPulsos = 0;

static void contarPulso() {
  contadorPulsos++;
}

static void detenerDosificacion() {
  digitalWrite(PIN_RELE, HIGH); // Apaga el relé K1 inmediatamente
}

void iniciarLiquidos() {
  // Asegura que el relé inicie apagado (HIGH) antes de habilitar salida
  digitalWrite(PIN_RELE, HIGH);
  pinMode(PIN_RELE, OUTPUT);

  pinMode(PIN_SENSOR_FLUJO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR_FLUJO), contarPulso, RISING);

  Serial.print(F("[LIQUIDOS] Sistema de dosificacion listo. Objetivo: "));
  Serial.print(CANTIDAD_OBJETIVO_ML, 1);
  Serial.println(F(" ml"));
}

bool dispensarLiquido(const char* codigo, const char* nombreProducto) {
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

void ejecutarModoPruebaLiquidos() {
  detenerDosificacion();
  iluminarProductoSeleccionado(-1);

  noInterrupts();
  contadorPulsos = 0;
  interrupts();

  Serial.print(F("[LIQUIDOS][TEST] Modo prueba liquidos iniciado (*88#). B1=Manual, B2=Test "));
  Serial.print((uint16_t)CANTIDAD_OBJETIVO_ML);
  Serial.println(F("ml, C=Reset, B3=Salir"));

  bool bombaOn = false;
  unsigned long ultimosPulsos = 0;
  unsigned long ultimoRefresco = 0;
  bool actualizarUI = true;

  limpiarPantalla();
  while (botonCancelarPresionado()) {
    delay(20);
  }

  while (true) {
    if (botonCancelarPresionado()) {
      break;
    }

    char tecla = leerTeclado();
    if (tecla == 'C') {
      noInterrupts();
      contadorPulsos = 0;
      interrupts();
      ultimosPulsos = 0;
      actualizarUI = true;
    }

    bool b1 = botonSigPresionado();
    bool b2 = botonOkPresionado();

    if (b2 && !b1) {
      detenerDosificacion();
      bombaOn = false;
      while (botonOkPresionado()) {
        delay(20);
      }

      char nombreTest[16];
      snprintf_P(nombreTest, sizeof(nombreTest), PSTR("Test %uml"), (uint16_t)CANTIDAD_OBJETIVO_ML);

      iluminarProductoSeleccionado(6);
      bool ok = dispensarLiquido("07", nombreTest);
      detenerDosificacion();
      iluminarProductoSeleccionado(-1);

      char resTest[21];
      snprintf_P(resTest, sizeof(resTest), PSTR("Test %uml: %s"),
                 (uint16_t)CANTIDAD_OBJETIVO_ML, ok ? "OK" : "FALLO");

      limpiarPantalla();
      escribirLinea(0, F("== PRUEBA LIQUIDOS ="));
      escribirLinea(1, resTest);
      delay(1000);

      while (botonCancelarPresionado()) {
        delay(20);
      }
      limpiarPantalla();
      actualizarUI = true;
      continue;
    }

    if (b1 != bombaOn) {
      bombaOn = b1;
      if (bombaOn) {
        digitalWrite(PIN_RELE, LOW);
        iluminarProductoSeleccionado(6);
      } else {
        detenerDosificacion();
        iluminarProductoSeleccionado(-1);
      }
      actualizarUI = true;
    }

    noInterrupts();
    unsigned long pulsosActuales = contadorPulsos;
    interrupts();

    if (pulsosActuales != ultimosPulsos && (millis() - ultimoRefresco >= 150UL)) {
      ultimosPulsos = pulsosActuales;
      actualizarUI = true;
    }

    if (actualizarUI) {
      actualizarUI = false;
      ultimoRefresco = millis();
      ultimosPulsos = pulsosActuales;

      float volMl = (float)pulsosActuales / FACTOR_CALIBRACION;
      uint16_t mlDec = (uint16_t)(volMl * 10.0f);

      char linea1[21];
      char linea2[21];
      char linea3[21];
      snprintf_P(linea1, sizeof(linea1), PSTR("Bomba:%-3s P:%6lu  "),
                 bombaOn ? "ON" : "OFF", pulsosActuales);
      snprintf_P(linea2, sizeof(linea2), PSTR("Vol:%3u.%u ml   [C:0]"),
                 mlDec / 10, mlDec % 10);
      snprintf_P(linea3, sizeof(linea3), PSTR("B1:Man B2:%uml B3:Ex"),
                 (uint16_t)CANTIDAD_OBJETIVO_ML);

      escribirLinea(0, F("== PRUEBA LIQUIDOS ="));
      escribirLinea(1, linea1);
      escribirLinea(2, linea2);
      escribirLinea(3, linea3);

      Serial.print(F("[LIQUIDOS][TEST] Bomba="));
      Serial.print(bombaOn ? F("ON") : F("OFF"));
      Serial.print(F(" Pulsos="));
      Serial.print(pulsosActuales);
      Serial.print(F(" Vol="));
      Serial.print(volMl, 1);
      Serial.println(F(" ml"));
    }

    delay(15);
  }

  detenerDosificacion();
  iluminarProductoSeleccionado(-1);
  while (botonCancelarPresionado()) {
    delay(20);
  }
  Serial.println(F("[LIQUIDOS][TEST] Modo prueba liquidos finalizado."));
}

#endif
