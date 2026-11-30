#include "solidos.h"
#include "interfaz/pantalla.h"

// Pines libres para el grupo de Sólidos: 9, 10, 11, 12, 13 y A3
// Ejemplo:
// const uint8_t PIN_MOTOR_1 = 9;
// const uint8_t PIN_FIN_CARRERA_1 = 10;

void iniciarSolidos() {
  // Configurar aquí los pinMode() de los motores y sensores de Sólidos.
  // Ejemplo: pinMode(PIN_MOTOR_1, OUTPUT);
  Serial.println(F("[SOLIDOS] Simulacion lista (pines libres: 9-13, A3)"));
}

bool dispensarSolido(const char* codigo, const char* nombreProducto) {
  // Reemplazar esta simulación con el giro del motor y lectura de sensor.
  // Productos disponibles ("01" a "06"): 2 reales + 4 simulados con LED.
  // Ejemplo:
  // if (strcmp(codigo, "01") == 0) {
  //   digitalWrite(PIN_MOTOR_1, HIGH);
  //   ... esperar sensor ...
  //   digitalWrite(PIN_MOTOR_1, LOW);
  //   return true; // o false si hubo atasco
  // }

  Serial.print(F("[SOLIDOS] Simulando entrega ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Snack");

  char linea2[21];
  snprintf(linea2, sizeof(linea2), "[%s] %.15s",
           codigo ? codigo : "--",
           nombreProducto ? nombreProducto : "Snack");
  mostrarMensajeTemporal("Entregando Snack...", linea2, 800, "Simulacion Solidos", "");
  return true;
}
