#include <Arduino.h>
#include <Wire.h>
#include "tipos.h"
#include "inventario.h"
#include "seleccion.h"
#include "pagos.h"
#include "solidos.h"
#include "liquidos.h"
#include "interfaz/pantalla.h"
#include "interfaz/entrada.h"
#include "interfaz/sonido.h"
#include "interfaz/indicadores.h"

// Modo activo de la máquina de estados
static Modo modoActual = MODO_BIENVENIDA;
static bool pantallaBienvenidaLista = false;

// Detector del código secreto (*77#) en cualquier estado
static char bufferSecreto[5] = "    ";
static const char CODIGO_SECRETO[] = "*77#";

static bool detectarCodigoSecreto(char tecla) {
  bufferSecreto[0] = bufferSecreto[1];
  bufferSecreto[1] = bufferSecreto[2];
  bufferSecreto[2] = bufferSecreto[3];
  bufferSecreto[3] = tecla;
  bufferSecreto[4] = '\0';

  if (strcmp(bufferSecreto, CODIGO_SECRETO) == 0) {
    memset(bufferSecreto, ' ', 4);
    return true;
  }
  return false;
}

// Realiza la entrega física de cada producto en el carrito (Sólidos o Líquidos)
static void ejecutarEntregaProductos() {
  uint8_t total = obtenerTotalProductos();
  for (uint8_t i = 0; i < total; i++) {
    Producto* p = obtenerProductoPorIndice(i);
    if (p != nullptr && p->enCarrito > 0) {
      for (uint8_t c = 0; c < p->enCarrito; c++) {
        bool entregado = false;
        if (p->tipo == TIPO_SOLIDO) {
          entregado = dispensarSolido(p->codigo, p->nombre);
        } else if (p->tipo == TIPO_LIQUIDO) {
          entregado = dispensarLiquido(p->codigo, p->nombre);
        }

        if (entregado) {
          animarDispensadoProducto(i, 600);
        } else {
          sonarError();
          limpiarPantalla();
          escribirLinea(0, F("  ERROR DE ENTREGA  "));
          escribirLinea(1, p->nombre);
          escribirLinea(2, F("Verifique mecanismo"));
          delay(1500);
        }
      }
    }
  }
  // Una vez entregado todo, apaga LEDs de productos, descuenta stock y despide con melodía
  iluminarProductoSeleccionado(-1);
  descontarStockVendido();
  sonarEntrega();
  mostrarMensajeTemporal(F("===================="), F("   MUCHAS GRACIAS   "), 1800,
                         F("  POR SU COMPRA!    "), F("===================="));
}

void setup() {
  Serial.begin(115200);

  Wire.begin();
  Wire.setWireTimeout(25000, true);

  // Inicialización de hardware compartido de interfaz
  iniciarPantalla();
  iniciarEntradas();
  iniciarSonido();
  iniciarIndicadores();

  // Inicialización de inventario y módulos lógicos/mecánicos
  iniciarInventario();
  iniciarSolidos();
  iniciarLiquidos();

  modoActual = MODO_BIENVENIDA;
  pantallaBienvenidaLista = false;
  Serial.println(F("[SISTEMA] DualVend listo: 3 botones + LEDs 74HC595 + pines Liquidos (2,4,7) reservados"));
}

void loop() {
  // 1. Lectura de periféricos de entrada compartidos
  Boton boton = leerPulsador();
  char tecla = leerTeclado();

  // Easter egg oculto (*77#)
  if (tecla != '\0' && detectarCodigoSecreto(tecla)) {
    mostrarLineas(F("********************"),
                  F("   MODO SECRETO!    "),
                  F("   DualVend Party   "),
                  F("********************"));
    ejecutarEasterEggLeds();
    vaciarCarrito();
    reiniciarSaldoPago();
    modoActual = MODO_BIENVENIDA;
    pantallaBienvenidaLista = false;
    return;
  }

  // 2. BOTÓN DE CANCELACIÓN / DEVOLUCIÓN GLOBAL (Pin 5)
  if (boton == BOTON_CANCELAR) {
    if (modoActual != MODO_BIENVENIDA) {
      iluminarProductoSeleccionado(-1);
      sonarError();
      Serial.println(F("[CANCEL] Operacion cancelada por el usuario"));

      if (modoActual == MODO_COBRO && obtenerSaldoIngresado() > 0) {
        uint32_t saldo = obtenerSaldoIngresado();
        char lineaSaldo[21];
        snprintf_P(lineaSaldo, sizeof(lineaSaldo), PSTR("Devolviendo $%lu"), (unsigned long)saldo);
        limpiarPantalla();
        escribirLinea(0, F(" OPERACION CANCEL.  "));
        escribirLinea(1, lineaSaldo);
        escribirLinea(2, F(" Retire sus monedas "));
        escribirLinea(3, F(" Vuelva a intentar  "));
        mostrarDevolucionMonedas(saldo);
        delay(1800);
        reiniciarSaldoPago();
      } else {
        mostrarMensajeTemporal(F(" OPERACION CANCEL.  "), F(" Pedido cancelado   "), 1500,
                               F(" Sin saldo ingresado"), F(" Vuelva a intentar  "));
      }

      vaciarCarrito();
      modoActual = MODO_BIENVENIDA;
      pantallaBienvenidaLista = false;
      return;
    }
  }

  // 3. DIRECTOR DE ESTADOS (FSM)
  switch (modoActual) {
    // --- ESTADO 1: BIENVENIDA ---
    case MODO_BIENVENIDA:
      if (!pantallaBienvenidaLista) {
        mostrarLineas(F("********************"),
                      F("    DUALVEND 2.0    "),
                      F("  Snacks & Bebidas  "),
                      F(" [B1/B2] Iniciar    "));
        pantallaBienvenidaLista = true;
      }
      if (boton == BOTON_SIG_500 || boton == BOTON_OK_1000 || tecla != '\0') {
        sonarAceptado();
        vaciarCarrito();
        iniciarSeleccion();
        modoActual = MODO_SELECCION;
        pantallaBienvenidaLista = false;
      }
      break;

    // --- ESTADO 2: SELECCIÓN DE PRODUCTOS ---
    case MODO_SELECCION:
      if (procesarSeleccion(boton, tecla) == SELECCION_LISTO_IR_A_PAGOS) {
        iniciarPago(calcularTotalCarrito());
        modoActual = MODO_COBRO;
      }
      break;

    // --- ESTADO 3: COBRO Y RECEPCIÓN DE DINERO ---
    case MODO_COBRO: {
      ResultadoPago res = procesarPago(boton, tecla);
      if (res == PAGO_EXITOSO) {
        modoActual = MODO_ENTREGA;
      } else if (res == PAGO_CANCELADO) {
        iluminarProductoSeleccionado(-1);
        vaciarCarrito();
        reiniciarSaldoPago();
        modoActual = MODO_BIENVENIDA;
        pantallaBienvenidaLista = false;
      }
      break;
    }

    // --- ESTADO 4: ENTREGA FÍSICA Y DESCUENTO DE STOCK ---
    case MODO_ENTREGA:
      ejecutarEntregaProductos();
      modoActual = MODO_BIENVENIDA;
      pantallaBienvenidaLista = false;
      break;
  }
}
