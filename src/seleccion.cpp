#include "seleccion.h"
#include "interfaz/pantalla.h"
#include "interfaz/sonido.h"
#include "interfaz/indicadores.h"
#include "inventario.h"

// Submodos internos de la experiencia de selección
enum SubmodoSeleccion {
  SUBMODO_CATALOGO,          // Viendo producto por código / teclado / botones
  SUBMODO_PREGUNTA_CARRITO   // Preguntando si desea agregar otro o ir a pagar
};

static SubmodoSeleccion submodo = SUBMODO_CATALOGO;
static uint8_t indiceActual = 0;
static char bufferCodigo[3] = {'0', '1', '\0'};
static uint8_t posBuffer = 0;
static bool pantallaSucia = true;

static void sincronizarCodigoConIndice() {
  Producto* p = obtenerProductoPorIndice(indiceActual);
  if (p != nullptr) {
    bufferCodigo[0] = p->codigo[0];
    bufferCodigo[1] = p->codigo[1];
    bufferCodigo[2] = '\0';
  }
  posBuffer = 0;
}

void iniciarSeleccion() {
  indiceActual = 0;
  submodo = SUBMODO_CATALOGO;
  sincronizarCodigoConIndice();
  iluminarProductoSeleccionado((int8_t)indiceActual);
  pantallaSucia = true;
}

static void dibujarPantallaSeleccion() {
  if (!pantallaSucia) return;
  pantallaSucia = false;

  char linea[21];
  limpiarPantalla();

  if (submodo == SUBMODO_CATALOGO) {
    Producto* p = obtenerProductoPorIndice(indiceActual);

    // Fila 0: Código y Nombre del producto
    snprintf_P(linea, sizeof(linea), PSTR("Cod:[%-2s] %-11s"),
               bufferCodigo,
               p ? p->nombre : "???");
    escribirLinea(0, linea);

    // Fila 1: Precio unitario
    snprintf_P(linea, sizeof(linea), PSTR("Precio:  $%lu"),
               p ? (unsigned long)p->precio : 0UL);
    escribirLinea(1, linea);

    // Fila 2: Disponibilidad y lo que lleva agregado en el pedido (máx. 20 chars)
    snprintf_P(linea, sizeof(linea), PSTR("Disp:%-2u  Carrito:%-2u"),
               obtenerStockDisponible(indiceActual),
               p ? p->enCarrito : 0);
    escribirLinea(2, linea);

    // Fila 3: Instrucciones en pantalla
    escribirLinea(3, F("B1:Sig       B2:Add"));
  }
  else if (submodo == SUBMODO_PREGUNTA_CARRITO) {
    escribirLinea(0, F("=== TU CARRITO ==="));

    snprintf_P(linea, sizeof(linea), PSTR("Items: %-2u unidades"), calcularCantidadTotalCarrito());
    escribirLinea(1, linea);

    snprintf_P(linea, sizeof(linea), PSTR("Total: $%7lu"), (unsigned long)calcularTotalCarrito());
    escribirLinea(2, linea);

    escribirLinea(3, F("B1:+Otro   B2:Pagar"));
  }
}

ResultadoSeleccion procesarSeleccion(Boton boton, char tecla) {
  // 1. Manejo en modo CATÁLOGO
  if (submodo == SUBMODO_CATALOGO) {
    // A. Marcación numérica en teclado matricial ('0'..'9') para futuro I2C
    if (tecla >= '0' && tecla <= '9') {
      sonarClick();
      if (posBuffer == 0) {
        bufferCodigo[0] = tecla;
        bufferCodigo[1] = '-';
        posBuffer = 1;
        pantallaSucia = true;
      } else if (posBuffer == 1) {
        bufferCodigo[1] = tecla;
        posBuffer = 0;

        int8_t encontrado = buscarIndicePorCodigo(bufferCodigo);
        if (encontrado >= 0) {
          indiceActual = (uint8_t)encontrado;
          iluminarProductoSeleccionado((int8_t)indiceActual);
          sonarClick();
        } else {
          sonarError();
          sincronizarCodigoConIndice();
        }
        pantallaSucia = true;
      }
    } 
    // B. Navegación con Botón 1 (Siguiente) o teclas A/B/C
    else if (tecla == 'A') {
      sonarClick();
      if (indiceActual == 0) {
        indiceActual = obtenerTotalProductos() - 1;
      } else {
        indiceActual--;
      }
      sincronizarCodigoConIndice();
      iluminarProductoSeleccionado((int8_t)indiceActual);
      pantallaSucia = true;
    } 
    else if (tecla == 'B' || boton == BOTON_SIG_500) {
      sonarClick();
      indiceActual = (indiceActual + 1) % obtenerTotalProductos();
      sincronizarCodigoConIndice();
      iluminarProductoSeleccionado((int8_t)indiceActual);
      pantallaSucia = true;
    } 
    else if (tecla == 'C' || tecla == '*') {
      sonarClick();
      sincronizarCodigoConIndice();
      pantallaSucia = true;
    }

    // C. Botón 2 (OK / Agregar al carrito) o tecla '#'
    if (boton == BOTON_OK_1000 || tecla == '#') {
      if (agregarAlCarrito(indiceActual)) {
        sonarAceptado();
        Producto* p = obtenerProductoPorIndice(indiceActual);
        char msg[21];
        snprintf_P(msg, sizeof(msg), PSTR("+1 %s"), p ? p->nombre : "");
        limpiarPantalla();
        escribirLinea(0, F(" Producto Agregado! "));
        escribirLinea(1, msg);
        escribirLinea(2, F("Agregado a tu pedido"));
        escribirLinea(3, F("Espere un momento..."));
        delay(900);
        iluminarProductoSeleccionado(-1);
        submodo = SUBMODO_PREGUNTA_CARRITO;
      } else {
        sonarError();
        mostrarMensajeTemporal(F("  SIN STOCK DISP!   "), F("  Elija otro item   "), 1200,
                               F("No quedan unidades  "));
      }
      pantallaSucia = true;
    }
  }
  // 2. Manejo en modo PREGUNTA CARRITO
  else if (submodo == SUBMODO_PREGUNTA_CARRITO) {
    if (tecla == 'A' || tecla == 'B' || boton == BOTON_SIG_500) {
      sonarClick();
      submodo = SUBMODO_CATALOGO;
      sincronizarCodigoConIndice();
      iluminarProductoSeleccionado((int8_t)indiceActual);
      pantallaSucia = true;
    } 
    else if (boton == BOTON_OK_1000 || tecla == '#') {
      sonarAceptado();
      iluminarProductoSeleccionado(-1);
      return SELECCION_LISTO_IR_A_PAGOS;
    }
  }

  // Refrescar LCD si hubo cambios
  dibujarPantallaSeleccion();

  return SELECCION_EN_CURSO;
}
