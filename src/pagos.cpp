#include "pagos.h"
#include "interfaz/pantalla.h"
#include "interfaz/sonido.h"
#include "interfaz/indicadores.h"

// Variables internas del estado de cobro
static uint32_t totalACobrar = 0;
static uint32_t saldoIngresado = 0;
static bool pantallaSucia = true;

// ==============================================================================
// [ESPACIO PARA INTEGRANTE DE NFC]
// Recomendado: módulo PN532 por I2C (dir. 0x24) en pines A4/A5 -> 0 pines extra.
// OJO: un lector RC522 por SPI usa pines 9-13 y choca con los pines libres de Sólidos.
// ==============================================================================
void configurarPagos() {
  // Aquí puedes inicializar el lector NFC una sola vez al encender (ej. nfc.begin();)
}

static bool leerPagoNFC(uint32_t montoACobrar) {
  (void)montoACobrar;
  // TODO (NFC): detectar tarjeta, verificar saldo/UID y descontar montoACobrar.
  // Si el pago por NFC fue aprobado, retornar true.
  return false;
}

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

  snprintf(linea1, sizeof(linea1), " == ZONA DE COBRO ==");
  snprintf(linea2, sizeof(linea2), "Total:   $%7lu", (unsigned long)totalACobrar);
  snprintf(linea3, sizeof(linea3), "Ingreso: $%7lu", (unsigned long)saldoIngresado);
  snprintf(linea4, sizeof(linea4), "B1:+$500  B2:+$1000");

  mostrarLineas(linea1, linea2, linea3, linea4);
}

ResultadoPago procesarPago(Boton boton, char tecla) {
  // 1. Revisar si pagó con tarjeta NFC
  if (leerPagoNFC(totalACobrar)) {
    sonarAceptado();
    Serial.println(F("[PAGOS] Cobro aprobado por NFC!"));
    mostrarMensajeTemporal("   PAGO EXITOSO!    ",
                           " Pagado con tarjeta ",
                           1200,
                           "  Despachando orden ",
                           "Espere en bandeja...");
    saldoIngresado = 0;
    return PAGO_EXITOSO;
  }

  // 2. Simulación con pulsadores físicos obligatorios ($500 y $1000) o teclas 1/2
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

  // 3. Si el saldo cubre el valor de la compra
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
