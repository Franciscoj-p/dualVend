#include "pagos.h"
#include "herramientas/pantalla.h"
#include "herramientas/sonido.h"
#include "herramientas/indicadores.h"

// Variables internas del estado de cobro
static uint32_t totalACobrar = 0;
static uint32_t saldoIngresado = 0;
static bool pantallaSucia = true;

void iniciarPago(uint32_t montoTotal) {
  totalACobrar = montoTotal;
  saldoIngresado = 0;
  pantallaSucia = true;
  Serial.print(F("[PAGOS] Iniciando cobro. Monto requerido: $"));
  Serial.println(totalACobrar);
}

uint32_t obtenerMontoTotalACobrar() {
  return totalACobrar;
}

uint32_t obtenerSaldoIngresado() {
  return saldoIngresado;
}

void reiniciarSaldoPago() {
  saldoIngresado = 0;
}

static void dibujarPantallaPagos() {
  if (!pantallaSucia) return;
  pantallaSucia = false;

  char linea1[21];
  char linea2[21];
  char linea3[21];
  char linea4[21];

  snprintf(linea1, sizeof(linea1), "=== ZONA DE COBRO ===");
  snprintf(linea2, sizeof(linea2), "Total:   $%7lu", (unsigned long)totalACobrar);
  snprintf(linea3, sizeof(linea3), "Ingreso: $%7lu", (unsigned long)saldoIngresado);
  snprintf(linea4, sizeof(linea4), "B1:+$500  B2:+$1000");

  mostrarLineas(linea1, linea2, linea3, linea4);
}

ResultadoPago procesarPago(Boton boton, char tecla) {
  // Simulación con pulsadores físicos obligatorios ($500 y $1000)
  if (boton == BOTON_SIG_500 || tecla == '1') {
    saldoIngresado += 500;
    sonarMoneda();
    pantallaSucia = true;
    Serial.print(F("[PAGOS] Moneda ingresada: +$500. Saldo actual: $"));
    Serial.println(saldoIngresado);
  } else if (boton == BOTON_OK_1000 || tecla == '2') {
    saldoIngresado += 1000;
    sonarMoneda();
    pantallaSucia = true;
    Serial.print(F("[PAGOS] Moneda ingresada: +$1000. Saldo actual: $"));
    Serial.println(saldoIngresado);
  }

  // Si el saldo cubre el valor de la compra
  if (saldoIngresado >= totalACobrar) {
    uint32_t cambio = saldoIngresado - totalACobrar;
    sonarAceptado();
    Serial.println(F("[PAGOS] Cobro completado con exito!"));

    if (cambio > 0) {
      char lineaCambio[21];
      snprintf(lineaCambio, sizeof(lineaCambio), "Cambio: $%lu", (unsigned long)cambio);
      mostrarLineas("   PAGO EXITOSO!    ", lineaCambio, "Devolviendo monedas ", "Espere un momento...");
      mostrarDevolucionMonedas(cambio);
    } else {
      mostrarMensajeTemporal("   PAGO EXITOSO!    ", "  Despachando orden ", 1200, "Espere en bandeja...", "Gracias x su compra ");
    }

    saldoIngresado = 0;
    return PAGO_EXITOSO;
  }

  // Refrescar LCD si cambió el saldo
  dibujarPantallaPagos();

  return PAGO_EN_CURSO;
}
