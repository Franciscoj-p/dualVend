#include "liquidos.h"
#include "interfaz/pantalla.h"

// Pines reservados para el grupo de Líquidos:
// const uint8_t PIN_LIQ_CAUDALIMETRO = 2; // INT0
// const uint8_t PIN_LIQ_ACTIVAR      = 4; // Activación de dispensado
// const uint8_t PIN_LIQ_EXTRA        = 7; // Control / sensor adicional

void iniciarLiquidos() {
  // Configurar aquí pinMode() para los pines 2, 4 y 7.
  // Ejemplo:
  // pinMode(PIN_LIQ_ACTIVAR, OUTPUT);
  // digitalWrite(PIN_LIQ_ACTIVAR, LOW);
  // pinMode(PIN_LIQ_CAUDALIMETRO, INPUT_PULLUP);
  Serial.println(F("[LIQUIDOS] Simulacion lista (pines reservados: 2, 4, 7)"));
}

bool dispensarLiquido(const char* codigo, const char* nombreProducto) {
  // Reemplazar esta simulación con la activación real en el pin 4
  // y la medición por tiempo o caudalímetro en el pin 2.
  // Códigos de bebidas calientes: "07", "08" y "09".
  // Ejemplo:
  // digitalWrite(PIN_LIQ_ACTIVAR, HIGH);
  // ... contar pulsos del pin 2 o esperar tiempo calibrado ...
  // digitalWrite(PIN_LIQ_ACTIVAR, LOW);
  // return true; // o false si faltó líquido o falló el sensor

  Serial.print(F("[LIQUIDOS] Simulando bebida ["));
  Serial.print(codigo ? codigo : "--");
  Serial.print(F("] "));
  Serial.println(nombreProducto ? nombreProducto : "Bebida");

  char linea2[21];
  snprintf(linea2, sizeof(linea2), "[%s] %.15s",
           codigo ? codigo : "--",
           nombreProducto ? nombreProducto : "Bebida");
  mostrarMensajeTemporal("Sirviendo Bebida...", linea2, 800, "Simulacion Liquidos", "");
  return true;
}
