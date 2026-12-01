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

// Pines asignados al módulo de Sólidos (pines 9-13 y A3)
static const uint8_t PIN_TRIG    = 9;  // Sensor ultrasónico HC-SR04 TRIG
static const uint8_t PIN_ECHO    = 10; // Sensor ultrasónico HC-SR04 ECHO
static const uint8_t PIN_MOTOR_1 = 11; // Motor DC 1 ("01")
static const uint8_t PIN_MOTOR_2 = 12; // Motor DC 2 ("02")
static const uint8_t PIN_LED_1   = 13; // LED simulador de motor 1 ("03")
static const uint8_t PIN_LED_2   = A3; // LED simulador de motor 2 ("04")

// Parámetros de activación y detección
static const int DISTANCIA_MAXIMA       = 10;     // Distancia máxima (cm)
static const unsigned long TIEMPO_MOTOR = 1500UL; // Tiempo de giro/encendido (ms)

static void apagarTodo() {
  digitalWrite(PIN_MOTOR_1, LOW);
  digitalWrite(PIN_MOTOR_2, LOW);
  digitalWrite(PIN_LED_1, LOW);
  digitalWrite(PIN_LED_2, LOW);
}

static void apagarSensor() {
  digitalWrite(PIN_TRIG, LOW);
}

static bool comprobarProducto() {
  apagarSensor();

  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long duracion = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duracion == 0) {
    Serial.println(F("[SOLIDOS] No se detecto ningun objeto."));
    return false;
  }

  float distancia = (duracion * 0.0343f) / 2.0f;
  Serial.print(F("[SOLIDOS] Distancia medida: "));
  Serial.print(distancia);
  Serial.println(F(" cm"));

  if (distancia <= DISTANCIA_MAXIMA) {
    Serial.println(F("[SOLIDOS] Producto detectado correctamente."));
    return true;
  }

  Serial.println(F("[SOLIDOS] No se detecta producto en la zona."));
  return false;
}

static void activarActuadorYComprobar(uint8_t pinSalida) {
  digitalWrite(pinSalida, HIGH);
  delay(TIEMPO_MOTOR);
  digitalWrite(pinSalida, LOW);

  // TODO (HC-SR04): usar el bool devuelto por comprobarProducto() al definir el ajuste del sensor
  comprobarProducto();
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
  Serial.println(F("[SOLIDOS] Modulo listo (M1:11, M2:12, L1:13, L2:A3, HC-SR04:9/10)"));
}

bool dispensarSolido(const char* codigo, const char* nombreProducto) {
  Serial.print(F("[SOLIDOS] Dispensando ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Snack");

  mostrarPantallaSolido(codigo, nombreProducto, F("Dispensando..."));

  if (codigo != nullptr && strcmp(codigo, "01") == 0) {
    activarActuadorYComprobar(PIN_MOTOR_1);
  } else if (codigo != nullptr && strcmp(codigo, "02") == 0) {
    activarActuadorYComprobar(PIN_MOTOR_2);
  } else if (codigo != nullptr && strcmp(codigo, "03") == 0) {
    activarActuadorYComprobar(PIN_LED_1);
  } else if (codigo != nullptr && strcmp(codigo, "04") == 0) {
    activarActuadorYComprobar(PIN_LED_2);
  } else {
    // Productos "05" y "06": simulados con su LED del 74HC595 en main.cpp
    delay(800);
  }

  return true;
}

#endif
