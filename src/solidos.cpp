#include "solidos.h"
#include "interfaz/pantalla.h"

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
  Serial.println(F("[SOLIDOS][SIM] Modo simulacion activo (pines 9-13, A3 sin uso)"));
}

bool dispensarSolido(const char* codigo, const char* nombreProducto) {
  Serial.print(F("[SOLIDOS][SIM] Simulando entrega ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Snack");

  mostrarPantallaSolido(codigo, nombreProducto, F("Simulando entrega..."));

  bool esSalidaMotorOLed = (codigo != nullptr) &&
    (strcmp(codigo, "01") == 0 || strcmp(codigo, "02") == 0 ||
     strcmp(codigo, "03") == 0 || strcmp(codigo, "04") == 0);
  delay(esSalidaMotorOLed ? 1500UL : 800UL);
  return true;
}

#else

#include "interfaz/entrada.h"

// Pines asignados al módulo de Sólidos (pines 9-13 y A3)
static const uint8_t PIN_MOTOR_1 = 11; // Motor DC 1 PWM ("01")
static const uint8_t PIN_MOTOR_2 = 9;  // Motor DC 2 PWM ("02")
static const uint8_t PIN_LED_1   = 13; // LED simulador de motor 1 ("03")
static const uint8_t PIN_LED_2   = A3; // LED simulador de motor 2 ("04")
static const uint8_t PIN_TRIG    = 12; // Sensor ultrasónico HC-SR04 TRIG
static const uint8_t PIN_ECHO    = 10; // Sensor ultrasónico HC-SR04 ECHO

// Parámetros de activación, detección y seguridad
static const int DISTANCIA_MAXIMA             = 10;     // Distancia máxima (cm)
static const uint8_t VELOCIDAD_MOTOR          = 40;     // Ciclo PWM (0-255)
static const unsigned long TIEMPO_MOTOR       = 1500UL; // Tiempo del primer giro/encendido (ms)
static const unsigned long TIEMPO_MAX_REINTENTO = 8000UL; // Máximo 8 s buscando caída en hardware real

static void apagarTodo() {
  digitalWrite(PIN_MOTOR_1, LOW);
  digitalWrite(PIN_MOTOR_2, LOW);
  digitalWrite(PIN_LED_1, LOW);
  digitalWrite(PIN_LED_2, LOW);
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

static bool activarMotor(uint8_t pinMotor) {
  // 1. Primer encendido con control PWM
  Serial.println(F("[SOLIDOS] Activando motor"));
  analogWrite(pinMotor, VELOCIDAD_MOTOR);
  delay(TIEMPO_MOTOR);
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
  analogWrite(pinMotor, VELOCIDAD_MOTOR);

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

static bool activarLED(uint8_t pinLed) {
  // Encendido único sin reintentos
  digitalWrite(pinLed, HIGH);
  delay(TIEMPO_MOTOR);
  digitalWrite(pinLed, LOW);

  comprobarProducto(true);
  return true;
}

void iniciarSolidos() {
  pinMode(PIN_MOTOR_1, OUTPUT);
  pinMode(PIN_MOTOR_2, OUTPUT);
  pinMode(PIN_LED_1, OUTPUT);
  pinMode(PIN_LED_2, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  apagarTodo();
  apagarSensor();
  Serial.println(F("[SOLIDOS] Modulo listo (M1:11, M2:9, L1:13, L2:A3, HC-SR04:12/10)"));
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
  if (codigo != nullptr && strcmp(codigo, "03") == 0) {
    return activarLED(PIN_LED_1);
  }
  if (codigo != nullptr && strcmp(codigo, "04") == 0) {
    return activarLED(PIN_LED_2);
  }

  // Productos "05" y "06": simulados con su LED del 74HC595 en main.cpp
  delay(800);
  return true;
}

#endif
