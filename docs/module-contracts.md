# Contratos de Módulos e Integración — DualVend

Guía oficial sobre cómo interactúan los módulos con `src/main.cpp`, qué datos comparten y qué funciones debe implementar cada grupo.

---

## 1. Datos Compartidos (`src/inventario.h`)

Fuente de la verdad para los **9 productos** (6 sólidos `"01".."06"` y 3 líquidos `"07".."09"`), precios, stock y carrito activo.

```cpp
enum TipoProducto { TIPO_SOLIDO, TIPO_LIQUIDO };

struct Producto {
  const char* codigo;      // "01".."09"
  const char* nombre;      // Ej: "Papas", "Cafe"
  uint16_t precio;         // Precio en pesos
  TipoProducto tipo;       // TIPO_SOLIDO o TIPO_LIQUIDO
  uint8_t stock;           // Stock disponible físico
  uint8_t enCarrito;       // Unidades en la compra actual
};
```

Funciones principales:
- `Producto* obtenerProductoPorIndice(uint8_t indice)`
- `int8_t buscarIndicePorCodigo(const char* codigo)`
- `bool agregarAlCarrito(uint8_t indice)`
- `uint32_t calcularTotalCarrito()`
- `void vaciarCarrito()`
- `void descontarStockVendido()`

---

## 2. Interfaz Compartida (`src/interfaz/`)

- **Pantalla (`interfaz/pantalla.h`):**
  - `mostrarLineas(l1, l2, l3, l4)`: muestra hasta 4 líneas en el LCD 20x4 I2C (`0x27`).
  - `mostrarMensajeTemporal(l1, l2, tiempoMs, l3, l4)`: muestra mensaje temporal con pausa.
- **Entradas (`interfaz/entrada.h`):**
  - `leerPulsador()`: devuelve `BOTON_SIG_500`, `BOTON_OK_1000`, `BOTON_CANCELAR` o `BOTON_NINGUNO`.
  - `leerTeclado()`: devuelve carácter del teclado 4x4 I2C (`0x20`) o `'\0'`.
  - `botonCancelarPresionado()`: devuelve `true` si el pin 5 está presionado.
- **Indicadores (`interfaz/indicadores.h`):**
  - `iluminarProductoSeleccionado(indice)`
  - `animarDispensadoProducto(indice, duracionMs)`
  - `mostrarDevolucionMonedas(montoADevolver)`
- **Sonido (`interfaz/sonido.h`):**
  - `sonarClick()`, `sonarAceptado()`, `sonarError()`, `sonarMoneda()`, `sonarEntrega()`, `sonarDevolucion500()`, `sonarDevolucion1000()`.

---

## 3. Módulo de Selección (`src/seleccion.h`)

- `void iniciarSeleccion()`: posiciona el cursor en el primer producto y enciende su LED.
- `ResultadoSeleccion procesarSeleccion(Boton boton, char tecla)`:
  - Maneja navegación (`B1` / `A` / `B`), código de 2 dígitos (`01`..`09`) y confirmación (`B2` / `#`).
  - Devuelve `SELECCION_EN_CURSO`, `SELECCION_LISTO_IR_A_PAGOS` o `SELECCION_CANCELADA`.

---

## 4. Módulo de Pagos y NFC (`src/pagos.h`)

- `void configurarPagos()`: llamado una sola vez en `setup()`. Espacio reservado para inicializar el lector NFC (recomendado **PN532 I2C `0x24`**).
- `void iniciarPago(uint32_t montoTotal)`: inicia el cobro con el total del carrito.
- `ResultadoPago procesarPago(Boton boton, char tecla)`:
  - Evalúa primero `leerPagoNFC(totalACobrar)` en `src/pagos.cpp`.
  - Suma `+$500` (`BOTON_SIG_500` o `'1'`) y `+$1000` (`BOTON_OK_1000` o `'2'`).
  - Devuelve `PAGO_EN_CURSO`, `PAGO_EXITOSO` o `PAGO_CANCELADO`.

---

## 5. Contratos de Dispensación Física (`src/solidos.h` y `src/liquidos.h`)

- **Sólidos (`src/solidos.h` — pines `9..13, A3`):**
  - `void iniciarSolidos();`
  - `bool dispensarSolido(const char* codigo, const char* nombreProducto);`
- **Líquidos (`src/liquidos.h` — pines `2, 4, 7`):**
  - `void iniciarLiquidos();`
  - `bool dispensarLiquido(const char* codigo, const char* nombreProducto);`

Ambas funciones retornan `true` si el producto fue entregado correctamente o `false` si ocurrió una falla/atasco. Al finalizar el carrito, `main.cpp` llama a `descontarStockVendido()` y regresa a `MODO_BIENVENIDA`.
