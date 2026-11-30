# DualVend — Máquina Expendedora (Taller de Ingeniería II)

Firmware en C++ / Arduino para **Arduino Uno (ATmega328P)** compilado con **PlatformIO** y simulable en **Wokwi**. Diseñado de forma modular para integrar por separado los subsistemas de **Interfaz/Pagos**, **Sólidos**, **Líquidos** y **NFC**.

---

## 1. Estructura de `src/`

```text
src/
├── main.cpp               # Director de estados: setup(), loop() y flujo general
├── tipos.h                # Enums compartidos (Boton, Modo, resultados)
├── inventario.h / .cpp    # Catálogo (9 productos), stock y carrito
├── seleccion.h / .cpp     # Navegación del catálogo y marcación por código
├── pagos.h / .cpp         # Cobro con monedas simuladas y espacio para NFC
├── solidos.h / .cpp       # Simulación de snacks ("01".."06") -> Grupo Sólidos
├── liquidos.h / .cpp      # Simulación de bebidas ("07".."09") -> Grupo Líquidos
└── interfaz/              # Hardware compartido de usuario
    ├── pantalla.h / .cpp      # LCD 20x4 I2C (0x27)
    ├── entrada.h / .cpp       # 3 pulsadores físicos + teclado 4x4 I2C (0x20)
    ├── indicadores.h / .cpp   # 11 LEDs con 2x SN74HC595N en cascada
    └── sonido.h / .cpp        # Buzzer pasivo (tonos, devolución y Easter egg)
```

---

## 2. Mapa de Pines — Arduino Uno

| Pin Arduino | Módulo | Uso |
| :--- | :--- | :--- |
| **0 (RX), 1 (TX)** | Sistema | Monitor Serie (`115200` baud) / carga de código |
| **2 (INT0)** | **Líquidos** *(reservado)* | Pulsos del caudalímetro |
| **3 (PWM)** | Interfaz | Buzzer pasivo (`tone()`) |
| **4** | **Líquidos** *(reservado)* | Señal de activación de dispensado |
| **5** | Interfaz | Botón 3: Cancelar / Devolución (`INPUT_PULLUP`) |
| **6** | Interfaz | Botón 1: Siguiente / `+$500` (`INPUT_PULLUP`) |
| **7** | **Líquidos** *(reservado)* | Control o sensor adicional de Líquidos |
| **8** | Interfaz | Botón 2: OK / Agregar / Pagar / `+$1000` (`INPUT_PULLUP`) |
| **9, 10, 11, 12, 13, A3** | **Sólidos** *(libres)* | 6 pines disponibles para motores y sensores de snacks |
| **A0, A1, A2** | Interfaz (`2×74HC595`) | `A0=DS`, `A1=SHCP`, `A2=STCP` -> 9 LEDs producto + 2 LEDs devolución |
| **A4 (SDA), A5 (SCL)** | Bus I2C compartido | LCD 20x4 (`0x27`), Teclado 4x4 PCF8574 (`0x20`), espacio NFC **PN532 (`0x24`)** |

> **Aviso importante sobre NFC:** usar un lector **PN532 por I2C** (dirección `0x24`, conectado a `A4/A5`, **0 pines extra**). Un lector **RC522 por SPI** ocupa los pines `10, 11, 12, 13` (y otro pin para `RST`) y chocaría directamente con los pines libres de **Sólidos**.

---

## 3. Guía de Integración para Compañeros

Cada integrante trabaja únicamente en su módulo sin necesidad de modificar `main.cpp` ni `interfaz/`:

### Grupo de Sólidos (`src/solidos.cpp`)
- Pines libres disponibles: **`9, 10, 11, 12, 13 y A3`**.
- Códigos asignados en inventario: **`"01"` a `"06"`** (2 actuadores reales + 4 simulados con los LEDs existentes).
- Editar solamente:
  1. `iniciarSolidos()`: configurar `pinMode()` de motores, fines de carrera o sensores de caída.
  2. `dispensarSolido(const char* codigo, const char* nombreProducto)`: accionar el mecanismo según `codigo` y retornar `true` si el snack cayó, o `false` si hubo atasco/falla.

### Grupo de Líquidos (`src/liquidos.cpp`)
- Pines reservados exclusivos: **`2` (`INT0` caudalímetro)**, **`4` (activación)** y **`7` (extra)**.
- Códigos asignados en inventario: **`"07"` (Cafe)**, **`"08"` (ChocoCal)**, **`"09"` (Aromatica)**.
- Editar solamente:
  1. `iniciarLiquidos()`: configurar `pinMode()` de los pines `2, 4, 7`.
  2. `dispensarLiquido(const char* codigo, const char* nombreProducto)`: activar el pin `4`, medir volumen/tiempo con el pin `2` y retornar `true` si sirvió bien o `false` si faltó líquido.

### Integrante de Pagos / NFC (`src/pagos.cpp` + `platformio.ini`)
- Hardware recomendado: **PN532 por I2C (`0x24`)** en `A4/A5`.
- Editar solamente:
  1. `platformio.ini`: agregar la librería NFC en `lib_deps` (si se usa una externa).
  2. `configurarPagos()`: inicializar el lector NFC una sola vez al arrancar (`setup()`).
  3. `leerPagoNFC(uint32_t montoACobrar)`: detectar la tarjeta, validar saldo/UID, descontar `montoACobrar` y retornar `true` cuando el pago quede aprobado.

---

## 4. Controles de Uso (Simulación Actual)

- **Bienvenida:** presionar `B1`, `B2` o cualquier tecla del teclado 4x4.
- **Selección:**
  - `B1` (Pin 6) o tecla `B`: avanzar producto (`A` retrocede).
  - Teclado numérico (`01`..`09`): ir directo al producto (`C` o `*` borra).
  - `B2` (Pin 8) o `#`: agregar al carrito y luego confirmar **Ir a pagar**.
- **Pagos:** `B1` o tecla `1` suma `+$500`; `B2` o tecla `2` suma `+$1000`. Si sobra cambio, parpadean los LEDs de `$1000`/`$500` con tonos distintos en el buzzer.
- **Cancelar / Devolver:** `B3` (Pin 5) cancela en cualquier pantalla y devuelve el saldo si estaba pagando.

---

## 5. Comandos PlatformIO

```bash
# Compilar firmware
pio run

# Compilar y subir al Arduino Uno conectado
pio run -t upload

# Abrir monitor serie (115200 baud)
pio device monitor
```
