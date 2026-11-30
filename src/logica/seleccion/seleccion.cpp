#include "seleccion.h"
#include "herramientas/pantalla.h"
#include "herramientas/sonido.h"
#include "herramientas/indicadores.h"
#include "datos/inventario.h"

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

  char linea1[21];
  char linea2[21];
  char linea3[21];
  char linea4[21];

  if (submodo == SUBMODO_CATALOGO) {
    Producto* p = obtenerProductoPorIndice(indiceActual);
    
    // Fila 0: Código y Nombre del producto
    snprintf(linea1, sizeof(linea1), "Cod:[%-2s] %-11s", 
             bufferCodigo, 
             p ? p->nombre : "???");

    // Fila 1: Precio unitario
    snprintf(linea2, sizeof(linea2), "Precio:  $%lu", 
             p ? (unsigned long)p->precio : 0UL);

    // Fila 2: Disponibilidad y lo que lleva agregado en el pedido
    snprintf(linea3, sizeof(linea3), "Disp: %-2u  Carrito: %-2u", 
             obtenerStockDisponible(indiceActual),
             p ? p->enCarrito : 0);

    // Fila 3: Instrucciones en pantalla
    snprintf(linea4, sizeof(linea4), "B1:Sig       B2:Add");

    mostrarLineas(linea1, linea2, linea3, linea4);
  } 
  else if (submodo == SUBMODO_PREGUNTA_CARRITO) {
    snprintf(linea1, sizeof(linea1), "=== TU CARRITO ===");
    snprintf(linea2, sizeof(linea2), "Items: %-2u unidades", calcularCantidadTotalCarrito());
    snprintf(linea3, sizeof(linea3), "Total: $%7lu", (unsigned long)calcularTotalCarrito());
    snprintf(linea4, sizeof(linea4), "B1:+Otro   B2:Pagar");

    mostrarLineas(linea1, linea2, linea3, linea4);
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
        snprintf(msg, sizeof(msg), "+1 %s", p ? p->nombre : "");
        mostrarMensajeTemporal(" Producto Agregado! ", msg, 900, "Agregado a tu pedido", "Espere un momento...");
        iluminarProductoSeleccionado(-1);
        submodo = SUBMODO_PREGUNTA_CARRITO;
      } else {
        sonarError();
        mostrarMensajeTemporal("  SIN STOCK DISP!   ", "  Elija otro item   ", 1200, "No quedan disponibles", "");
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
