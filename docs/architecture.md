# Arquitectura Modular del Proyecto — DualVend

## 1. Organización de Carpetas

El código está pensado con estructura plana y simple (nivel Taller 1) bajo el patrón **Director de Orquesta** (`main.cpp`):

```text
src/
├── main.cpp               --> DIRECTOR DE ORQUESTA: setup(), loop() y FSM
├── tipos.h                --> Enums compartidos (Boton, Modo, resultados)
├── inventario.h / .cpp    --> Catálogo (9 productos), stock y carrito
├── seleccion.h / .cpp     --> Lógica de navegación del catálogo y carrito
├── pagos.h / .cpp         --> Cobro con monedas simuladas y espacio para NFC
├── solidos.h / .cpp       --> Subsistema de snacks ("01".."06")
├── liquidos.h / .cpp      --> Subsistema de bebidas ("07".."09")
└── interfaz/              --> Drivers de hardware de interfaz
    ├── pantalla.h / .cpp      --> LCD 20x4 I2C (0x27)
    ├── entrada.h / .cpp       --> 3 pulsadores + teclado 4x4 I2C (0x20)
    ├── indicadores.h / .cpp   --> 11 LEDs vía 2x SN74HC595N en cascada
    └── sonido.h / .cpp        --> Buzzer pasivo (tonos y Easter egg)
```

---

## 2. Repartición del Trabajo por Integrantes

- **Interfaz y Selección (`src/interfaz/`, `src/seleccion.cpp`, `src/inventario.cpp`):**
  - Manejan pantalla LCD 20x4, teclado 4x4 I2C, pulsadores, LEDs y buzzer.
  - Al confirmar pedido, `procesarSeleccion()` devuelve `SELECCION_LISTO_IR_A_PAGOS`.
- **Integrante de Pagos / NFC (`src/pagos.cpp`):**
  - Gestiona `configurarPagos()` (espacio reservado para inicializar NFC) y `procesarPago()`.
  - Recibe monedas simuladas (`+$500` / `+$1000`) o pago por tarjeta NFC (`leerPagoNFC()`).
  - Al completar el cobro devuelve `PAGO_EXITOSO`.
- **Grupo de Sólidos (`src/solidos.cpp`):**
  - Dueños de los pines libres `9–13, A3` para motores y sensores de snacks (`"01".."06"`).
  - Implementan `iniciarSolidos()` y `dispensarSolido(codigo, nombreProducto)`.
- **Grupo de Líquidos (`src/liquidos.cpp`):**
  - Dueños de los pines reservados `2, 4, 7` para bebidas calientes (`"07".."09"`).
  - Implementan `iniciarLiquidos()` y `dispensarLiquido(codigo, nombreProducto)`.
- **Director de Orquesta (`src/main.cpp`):**
  - Coordina los modos (`MODO_BIENVENIDA`, `MODO_SELECCION`, `MODO_COBRO`, `MODO_ENTREGA`) sin contener lógica interna de motores ni bombas.
