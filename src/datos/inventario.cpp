#include "inventario.h"

// ==============================================================================
// [CONFIGURACIÓN DEL CATÁLOGO FÍSICO DE LA MÁQUINA]
// Puedes cambiar los productos, precios, códigos, stock inicial o agregar más.
// Si agregas más productos, asegúrate de actualizar TOTAL_PRODUCTOS.
// ==============================================================================
static const uint8_t TOTAL_PRODUCTOS = 9;

static Producto catalogo[TOTAL_PRODUCTOS] = {
  // Código, Nombre,      Precio, Tipo de entrega, Stock inicial, Carrito
  // 6 comestibles empacados (Sólidos)
  {"01",    "Papas",     1500,   TIPO_SOLIDO,     5,             0},
  {"02",    "Galletas",  1000,   TIPO_SOLIDO,     5,             0},
  {"03",    "Chocolate", 2000,   TIPO_SOLIDO,     5,             0},
  {"04",    "Mani",      1500,   TIPO_SOLIDO,     5,             0},
  {"05",    "Torta",     2500,   TIPO_SOLIDO,     5,             0},
  {"06",    "Gomitas",   1000,   TIPO_SOLIDO,     5,             0},
  // 3 bebidas calientes (Líquidos)
  {"07",    "Cafe",      1500,   TIPO_LIQUIDO,    5,             0},
  {"08",    "ChocoCal",  2000,   TIPO_LIQUIDO,    5,             0},
  {"09",    "Aromatica", 1000,   TIPO_LIQUIDO,    5,             0}
};

void iniciarInventario() {
  vaciarCarrito();
}

uint8_t obtenerTotalProductos() {
  return TOTAL_PRODUCTOS;
}

Producto* obtenerProductoPorIndice(uint8_t indice) {
  if (indice < TOTAL_PRODUCTOS) {
    return &catalogo[indice];
  }
  return nullptr;
}

int8_t buscarIndicePorCodigo(const char* codigo) {
  if (codigo == nullptr) return -1;
  for (uint8_t i = 0; i < TOTAL_PRODUCTOS; i++) {
    if (catalogo[i].codigo[0] == codigo[0] && catalogo[i].codigo[1] == codigo[1]) {
      return (int8_t)i;
    }
  }
  return -1;
}

uint8_t obtenerStockDisponible(uint8_t indice) {
  if (indice < TOTAL_PRODUCTOS) {
    if (catalogo[indice].stock >= catalogo[indice].enCarrito) {
      return catalogo[indice].stock - catalogo[indice].enCarrito;
    }
  }
  return 0;
}

bool agregarAlCarrito(uint8_t indice) {
  if (indice < TOTAL_PRODUCTOS) {
    if (catalogo[indice].enCarrito < catalogo[indice].stock) {
      catalogo[indice].enCarrito++;
      return true;
    }
  }
  return false;
}

uint32_t calcularTotalCarrito() {
  uint32_t total = 0;
  for (uint8_t i = 0; i < TOTAL_PRODUCTOS; i++) {
    total += (uint32_t)catalogo[i].enCarrito * catalogo[i].precio;
  }
  return total;
}

uint8_t calcularCantidadTotalCarrito() {
  uint8_t cantidad = 0;
  for (uint8_t i = 0; i < TOTAL_PRODUCTOS; i++) {
    cantidad += catalogo[i].enCarrito;
  }
  return cantidad;
}

void vaciarCarrito() {
  for (uint8_t i = 0; i < TOTAL_PRODUCTOS; i++) {
    catalogo[i].enCarrito = 0;
  }
}

void descontarStockVendido() {
  for (uint8_t i = 0; i < TOTAL_PRODUCTOS; i++) {
    if (catalogo[i].stock >= catalogo[i].enCarrito) {
      catalogo[i].stock -= catalogo[i].enCarrito;
    } else {
      catalogo[i].stock = 0;
    }
    catalogo[i].enCarrito = 0;
  }
}

