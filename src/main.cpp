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

// Detector de códigos secretos (*77# Easter egg, *99# Motores, *88# Líquidos)
enum CodigoSecreto {
  CODIGO_NINGUNO = 0,
  CODIGO_EASTER_EGG,
  CODIGO_PRUEBA_MOTORES,
  CODIGO_PRUEBA_LIQUIDOS
};

static char bufferSecreto[5] = "    ";
static const char CODIGO_SECRETO_PARTY[]    = "*77#";
static const char CODIGO_SECRETO_MOTORES[]  = "*99#";
static const char CODIGO_SECRETO_LIQUIDOS[] = "*88#";

static CodigoSecreto detectarCodigoSecreto(char tecla) {
  bufferSecreto[0] = bufferSecreto[1];
  bufferSecreto[1] = bufferSecreto[2];
  bufferSecreto[2] = bufferSecreto[3];
  bufferSecreto[3] = tecla;
  bufferSecreto[4] = '\0';

  if (strcmp(bufferSecreto, CODIGO_SECRETO_PARTY) == 0) {
    memset(bufferSecreto, ' ', 4);
    return CODIGO_EASTER_EGG;
  }
  if (strcmp(bufferSecreto, CODIGO_SECRETO_MOTORES) == 0) {
    memset(bufferSecreto, ' ', 4);
    return CODIGO_PRUEBA_MOTORES;
  }
  if (strcmp(bufferSecreto, CODIGO_SECRETO_LIQUIDOS) == 0) {
    memset(bufferSecreto, ' ', 4);
    return CODIGO_PRUEBA_LIQUIDOS;
  }
  return CODIGO_NINGUNO;
}

// Realiza la entrega física de cada producto en el carrito (Sólidos o Líquidos)
static void ejecutarEntregaProductos() {
  uint8_t total = obtenerTotalProductos();
  uint8_t totalEntregados = 0;

  for (uint8_t i = 0; i < total; i++) {
    Producto* p = obtenerProductoPorIndice(i);
    if (p != nullptr && p->enCarrito > 0) {
      uint8_t unidades = p->enCarrito;
      uint8_t entregadas = 0;

      for (uint8_t c = 0; c < unidades; c++) {
        // Mantiene encendido el LED del producto en el 74HC595 durante toda la entrega
        iluminarProductoSeleccionado((int8_t)i);

        bool entregado = false;
        if (p->tipo == TIPO_SOLIDO) {
          entregado = dispensarSolido(p->codigo, p->nombre);
        } else if (p->tipo == TIPO_LIQUIDO) {
          entregado = dispensarLiquido(p->codigo, p->nombre);
        }

        if (entregado) {
          entregadas++;
          totalEntregados++;
          animarDispensadoProducto(i, 600);
        } else {
          iluminarProductoSeleccionado(-1);
          sonarError();
          char lineaDevol[21];
          snprintf_P(lineaDevol, sizeof(lineaDevol), PSTR("Devolviendo $%lu"), (unsigned long)p->precio);

          limpiarPantalla();
          escribirLinea(0, F("  ERROR DE ENTREGA  "));
          escribirLinea(1, p->nombre);
          escribirLinea(2, lineaDevol);
          escribirLinea(3, F(" Retire sus monedas "));

          Serial.print(F("[ENTREGA][ERROR] Fallo en "));
          Serial.print(p->nombre);
          Serial.print(F(". Reembolsando $"));
          Serial.println(p->precio);

          mostrarDevolucionMonedas(p->precio);
          delay(1500);
        }
      }

      // Solo descontar del stock las unidades efectivamente entregadas
      p->enCarrito = entregadas;
    }
  }

  // Una vez procesado todo el carrito, apaga LEDs de productos y descuenta stock entregado
  iluminarProductoSeleccionado(-1);
  descontarStockVendido();

  if (totalEntregados > 0) {
    sonarEntrega();
    mostrarMensajeTemporal(F("===================="), F("   MUCHAS GRACIAS   "), 1800,
                           F("  POR SU COMPRA!    "), F("===================="));
  } else {
    mostrarMensajeTemporal(F(" COMPRA NO COMPLET. "), F("  Dinero devuelto   "), 1500,
                           F(" Disculpe molestias "));
  }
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

  // Códigos secretos (*77# Easter egg, *99# Prueba de motores)
  if (tecla != '\0') {
    CodigoSecreto secreto = detectarCodigoSecreto(tecla);
    if (secreto == CODIGO_EASTER_EGG) {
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
    if (secreto == CODIGO_PRUEBA_MOTORES) {
      iluminarProductoSeleccionado(-1);
      vaciarCarrito();
      reiniciarSaldoPago();
      ejecutarModoPruebaMotores();
      modoActual = MODO_BIENVENIDA;
      pantallaBienvenidaLista = false;
      return;
    }
    if (secreto == CODIGO_PRUEBA_LIQUIDOS) {
      iluminarProductoSeleccionado(-1);
      vaciarCarrito();
      reiniciarSaldoPago();
      ejecutarModoPruebaLiquidos();
      modoActual = MODO_BIENVENIDA;
      pantallaBienvenidaLista = false;
      return;
    }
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
