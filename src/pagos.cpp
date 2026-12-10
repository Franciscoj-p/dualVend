#include "pagos.h"
#include "interfaz/pantalla.h"
#include "interfaz/sonido.h"
#include "interfaz/indicadores.h"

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

  char linea[21];
  limpiarPantalla();

  escribirLinea(0, F(" == ZONA DE COBRO =="));

  snprintf_P(linea, sizeof(linea), PSTR("Total:   $%7lu"), (unsigned long)totalACobrar);
  escribirLinea(1, linea);

  snprintf_P(linea, sizeof(linea), PSTR("Ingreso: $%7lu"), (unsigned long)saldoIngresado);
  escribirLinea(2, linea);

  if (saldoIngresado >= totalACobrar) {
    escribirLinea(3, F("#:PAGAR  (+500/1000)"));
  } else {
    escribirLinea(3, F("B1:+$500  B2:+$1000"));
  }
}

ResultadoPago procesarPago(Boton boton, char tecla) {
  // 1. Simulación con pulsadores físicos ($500 y $1000) o teclas 1/2
  // Permite seguir acumulando sobresaldo hasta confirmar con '#'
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
  } else if (tecla == '#') {
    // 2. Confirmar pago solo cuando el usuario presione '#'
    if (saldoIngresado >= totalACobrar) {
      uint32_t cambio = saldoIngresado - totalACobrar;
      sonarAceptado();
      Serial.println(F("[PAGOS] Cobro completado con exito!"));

      if (cambio > 0) {
        char lineaCambio[21];
        snprintf_P(lineaCambio, sizeof(lineaCambio), PSTR("Cambio: $%lu"), (unsigned long)cambio);
        limpiarPantalla();
        escribirLinea(0, F("   PAGO EXITOSO!    "));
        escribirLinea(1, lineaCambio);
        escribirLinea(2, F("Devolviendo monedas "));
        escribirLinea(3, F("Espere un momento..."));
        mostrarDevolucionMonedas(cambio);
        delay(1800);
      } else {
        mostrarMensajeTemporal(F("   PAGO EXITOSO!    "), F("  Despachando orden "), 1200,
                               F("Espere en bandeja..."), F("Gracias x su compra "));
      }

      saldoIngresado = 0;
      return PAGO_EXITOSO;
    } else {
      sonarError();
      Serial.println(F("[PAGOS] Saldo insuficiente para confirmar."));
      mostrarMensajeTemporal(F("  SALDO INSUFICIENTE"), F("Ingrese mas dinero"), 1000);
      pantallaSucia = true;
    }
  }

  // Refrescar LCD si cambió el saldo
  dibujarPantallaPagos();

  return PAGO_EN_CURSO;
}
