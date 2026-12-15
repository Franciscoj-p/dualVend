#include "solidos.h"
#include "interfaz/pantalla.h"
#include "interfaz/entrada.h"

static void mostrarPantallaSolido(const char* codigo, const char* nombreProducto,
                                  const __FlashStringHelper* estado) {
  char linea2[21];
  snprintf_P(linea2, sizeof(linea2), PSTR("[%s] %.15s"),
             codigo ? codigo : "--",
             nombreProducto ? nombreProducto : "Snack");
  limpiarPantalla();
  escribirLinea(0, F("Entregando Snack..."));
  escribirLinea(1, linea2);
  escribirLinea(2, estado);
}

#ifdef SIMULAR_SOLIDOS

void iniciarSolidos() {
  Serial.println(F("[SOLIDOS][SIM] Modo simulacion activo (pines 9-12 sin uso)"));
}

bool dispensarSolido(const char* codigo, const char* nombreProducto) {
  Serial.print(F("[SOLIDOS][SIM] Simulando entrega ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Snack");

  mostrarPantallaSolido(codigo, nombreProducto, F("Simulando entrega..."));

  bool esMotor = (codigo != nullptr) &&
                 (strcmp(codigo, "01") == 0 || strcmp(codigo, "02") == 0);
  delay(esMotor ? 1500UL : 800UL);
  return true;
}

void ejecutarModoPruebaMotores() {
  Serial.println(F("[SOLIDOS][SIM] Modo prueba motores (*99#)"));
  limpiarPantalla();
  escribirLinea(0, F("PRUEBA MOTORES (SIM)"));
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
#include "interfaz/sonido.h"

// Pines asignados al módulo de Sólidos (pines 9-12)
static const uint8_t PIN_MOTOR_1 = 11; // Motor DC 1 PWM ("01")
static const uint8_t PIN_MOTOR_2 = 9;  // Motor DC 2 PWM ("02")
static const uint8_t PIN_TRIG    = 12; // Sensor ultrasónico HC-SR04 TRIG
static const uint8_t PIN_ECHO    = 10; // Sensor ultrasónico HC-SR04 ECHO

// Parámetros de activación, detección y seguridad
static const int DISTANCIA_MAXIMA             = 10;     // Distancia máxima (cm)
static const uint8_t VELOCIDAD_ARRANQUE       = 150;    // Pulso breve inicial para vencer inercia (0-255)
static const unsigned long TIEMPO_ARRANQUE    = 200UL;  // Duración del pulso de arranque (ms)
static const uint8_t VELOCIDAD_MOTOR          = 135;     // Ciclo PWM sostenido (0-255)
static const unsigned long TIEMPO_MOTOR       = 1500UL; // Tiempo total del primer giro/encendido (ms)
static const unsigned long TIEMPO_MAX_REINTENTO = 8000UL; // Máximo 8 s buscando caída en hardware real

static void apagarTodo() {
  digitalWrite(PIN_MOTOR_1, LOW);
  digitalWrite(PIN_MOTOR_2, LOW);
}

static void apagarSensor() {
  digitalWrite(PIN_TRIG, LOW);
}

static bool comprobarProducto(bool mostrarFallo) {
  apagarSensor();

  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long duracion = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duracion == 0) {
    if (mostrarFallo) {
      Serial.println(F("[SOLIDOS] No se detecto ningun objeto."));
    }
    return false;
  }

  float distancia = (duracion * 0.0343f) / 2.0f;
  if (distancia > 0.0f && distancia <= DISTANCIA_MAXIMA) {
    Serial.print(F("[SOLIDOS] Distancia medida: "));
    Serial.print(distancia);
    Serial.println(F(" cm"));
    Serial.println(F("[SOLIDOS] Producto detectado correctamente."));
    return true;
  }

  if (mostrarFallo) {
    Serial.print(F("[SOLIDOS] Distancia medida: "));
    Serial.print(distancia);
    Serial.println(F(" cm"));
    Serial.println(F("[SOLIDOS] No se detecta producto en la zona."));
  }
  return false;
}

static void encenderMotorConArranque(uint8_t pinMotor) {
  analogWrite(pinMotor, VELOCIDAD_ARRANQUE);
  delay(TIEMPO_ARRANQUE);
  analogWrite(pinMotor, VELOCIDAD_MOTOR);
}

static bool activarMotor(uint8_t pinMotor) {
  // 1. Primer encendido: arranque breve para vencer inercia y luego potencia baja
  Serial.println(F("[SOLIDOS] Activando motor"));
  encenderMotorConArranque(pinMotor);
  if (TIEMPO_MOTOR > TIEMPO_ARRANQUE) {
    delay(TIEMPO_MOTOR - TIEMPO_ARRANQUE);
  }
  analogWrite(pinMotor, 0);

  // Verificar si el producto cayó tras el primer encendido
  if (comprobarProducto(true)) {
    return true;
  }

  // 2. Si no detectó nada, volver a encender hasta detectar objeto (con corte de seguridad)
  Serial.println(F("[SOLIDOS] No se detecto producto. Encendiendo motor hasta detectar objeto..."));
  escribirLinea(2, F("Reintentando..."));
  escribirLinea(3, F("B3: Parada emerg."));

  unsigned long inicioReintento = millis();
  encenderMotorConArranque(pinMotor);

  while (!comprobarProducto(false)) {
    if (botonCancelarPresionado()) {
      digitalWrite(pinMotor, LOW);
      Serial.println(F("[SOLIDOS] Parada de emergencia por usuario (B3)."));
      return false;
    }
    if (millis() - inicioReintento >= TIEMPO_MAX_REINTENTO) {
      digitalWrite(pinMotor, LOW);
      Serial.println(F("[SOLIDOS][ALERTA] Tiempo maximo de reintento alcanzado: motor detenido."));
      return false;
    }
    delay(60); // Pausa breve entre lecturas para evitar eco residual
  }

  // 3. Detener inmediatamente al detectar
  digitalWrite(pinMotor, LOW);
  Serial.println(F("[SOLIDOS] Motor detenido."));
  return true;
}

void iniciarSolidos() {
  pinMode(PIN_MOTOR_1, OUTPUT);
  pinMode(PIN_MOTOR_2, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  apagarTodo();
  apagarSensor();
  Serial.println(F("[SOLIDOS] Modulo listo (M1:11, M2:9, HC-SR04:12/10; LEDs 03-06 via 74HC595)"));
}

bool dispensarSolido(const char* codigo, const char* nombreProducto) {
  Serial.print(F("[SOLIDOS] Dispensando ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Snack");

  mostrarPantallaSolido(codigo, nombreProducto, F("Dispensando..."));

  if (codigo != nullptr && strcmp(codigo, "01") == 0) {
    return activarMotor(PIN_MOTOR_1);
  }
  if (codigo != nullptr && strcmp(codigo, "02") == 0) {
    return activarMotor(PIN_MOTOR_2);
  }

  // Productos "03".."06": simulados con su LED del 74HC595 (encendido y parpadeo en main.cpp)
  delay(800);
  return true;
}

void ejecutarModoPruebaMotores() {
  apagarTodo();
  iniciarSonido(); // Asegura que Timer2 quede libre de tone() para PWM en Pin 11
  iluminarProductoSeleccionado(-1);

  Serial.println(F("[SOLIDOS][TEST] Modo prueba motores iniciado (*99#). B1=M1, B2=M2, A/B=PWM, C=Full/Suave, B3=Salir"));

  uint8_t pwmPrueba = VELOCIDAD_MOTOR;
  bool m1On = false;
  bool m2On = false;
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
    if (tecla == 'A') {
      pwmPrueba = (pwmPrueba <= 240) ? (uint8_t)(pwmPrueba + 15) : 255;
      actualizarUI = true;
    } else if (tecla == 'B') {
      pwmPrueba = (pwmPrueba >= 45) ? (uint8_t)(pwmPrueba - 15) : 30;
      actualizarUI = true;
    } else if (tecla == 'C') {
      pwmPrueba = (pwmPrueba == 255) ? VELOCIDAD_MOTOR : 255;
      actualizarUI = true;
    }

    bool b1 = botonSigPresionado();
    bool b2 = botonOkPresionado();
    bool nuevoM1 = b1 && !b2;
    bool nuevoM2 = b2 && !b1;

    if (nuevoM1 != m1On || nuevoM2 != m2On || actualizarUI) {
      m1On = nuevoM1;
      m2On = nuevoM2;
      actualizarUI = false;

      if (m1On) {
        digitalWrite(PIN_MOTOR_2, LOW);
        analogWrite(PIN_MOTOR_1, pwmPrueba);
        iluminarProductoSeleccionado(0);
      } else if (m2On) {
        digitalWrite(PIN_MOTOR_1, LOW);
        analogWrite(PIN_MOTOR_2, pwmPrueba);
        iluminarProductoSeleccionado(1);
      } else {
        apagarTodo();
        iluminarProductoSeleccionado(-1);
      }

      char linea1[21];
      char linea2[21];
      snprintf_P(linea1, sizeof(linea1), PSTR("PWM:%3u  A:+ B:- C:F"), pwmPrueba);
      snprintf_P(linea2, sizeof(linea2), PSTR("M1:%-3s        M2:%-3s"),
                 m1On ? "ON" : "OFF", m2On ? "ON" : "OFF");

      escribirLinea(0, F("== PRUEBA MOTORES =="));
      escribirLinea(1, linea1);
      escribirLinea(2, linea2);
      escribirLinea(3, F("B1:M1 B2:M2 B3:Salir"));

      Serial.print(F("[SOLIDOS][TEST] M1="));
      Serial.print(m1On ? F("ON") : F("OFF"));
      Serial.print(F(" M2="));
      Serial.print(m2On ? F("ON") : F("OFF"));
      Serial.print(F(" PWM="));
      Serial.println(pwmPrueba);
    }

    delay(15);
  }

  apagarTodo();
  iluminarProductoSeleccionado(-1);
  while (botonCancelarPresionado()) {
    delay(20);
  }
  Serial.println(F("[SOLIDOS][TEST] Modo prueba motores finalizado."));
}

#endif
