# DualVend — Máquina Expendedora (Taller de Ingeniería II)

Firmware en C++ / Arduino para **Arduino Uno (ATmega328P)** compilado con **PlatformIO** y simulable en **Wokwi**. Diseñado de forma modular para integrar por separado los subsistemas de **Interfaz/Pagos**, **Sólidos** y **Líquidos**.

---

## 1. Estructura de `src/`

```text
src/
├── main.cpp               # Director de estados: setup(), loop() y flujo general
├── tipos.h                # Enums compartidos (Boton, Modo, resultados)
├── inventario.h / .cpp    # Catálogo (9 productos), stock y carrito
├── seleccion.h / .cpp     # Navegación del catálogo y marcación por código
├── pagos.h / .cpp         # Cobro con monedas simuladas (+$500 / +$1000) y cambio
├── solidos.h / .cpp       # Motores DC PWM (11,9), LEDs (13,A3) y HC-SR04 (12,10) -> Sólidos
├── liquidos.h / .cpp      # Control real de bomba (pin 7) y caudalímetro (pin 2) -> Líquidos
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
| **4** | **Líquidos** *(reservado)* | Señal de inicio / disparo (`INPUT_PULLUP`, activo en `LOW`) |
| **5** | Interfaz | Botón 3: Cancelar / Devolución (`INPUT_PULLUP`) |
| **6** | Interfaz | Botón 1: Siguiente / `+$500` (`INPUT_PULLUP`) |
| **7** | **Líquidos** *(reservado)* | Relé de la bomba (activo en `LOW`) |
| **8** | Interfaz | Botón 2: OK / Agregar / Pagar / `+$1000` (`INPUT_PULLUP`) |
| **9, 11** | **Sólidos** | Motores DC PWM (`11=Motor 1` cod. `"01"`, `9=Motor 2` cod. `"02"`) |
| **10, 12** | **Sólidos** | Sensor ultrasónico HC-SR04 (`12=TRIG`, `10=ECHO`) |
| **13, A3** | **Sólidos** | LEDs simuladores de motor (`13=LED 1` cod. `"03"`, `A3=LED 2` cod. `"04"`) |
| **A0, A1, A2** | Interfaz (`2×74HC595`) | `A0=DS`, `A1=SHCP`, `A2=STCP` -> 9 LEDs producto + 2 LEDs devolución |
| **A4 (SDA), A5 (SCL)** | Bus I2C compartido | LCD 20x4 (`0x27`) y Teclado 4x4 PCF8574 (`0x20`) |

---

## 3. Guía de Integración para Compañeros

Cada integrante trabaja únicamente en su módulo sin necesidad de modificar `main.cpp` ni `interfaz/`:

### Grupo de Sólidos (`src/solidos.cpp`)
- Pines asignados: **`11` (`MOTOR_1` PWM), `9` (`MOTOR_2` PWM), `13` (`LED_1`), `A3` (`LED_2`), `12` (`TRIG`), `10` (`ECHO`)**.
- Integrado por código: `"01"` → `MOTOR_1` y `"02"` → `MOTOR_2` (primer giro de `1.5 s` + reintento guiado por HC-SR04 con corte de seguridad a `8 s` y parada `B3`), `"03"` → `LED_1` y `"04"` → `LED_2` (encendido único sin reintento), y `"05"`/`"06"` simulados con su LED del `74HC595`.

### Grupo de Líquidos (`src/liquidos.cpp`)
- Pines asignados: **`2` (`INT0` caudalímetro)**, **`7` (relé de bomba, activo en `LOW`)** y **`4` (señal de inicio `INPUT_PULLUP`, activo en `LOW`)**.
- Ya integrado con dosificación a `30 ml` (`5.88 pulsos/ml`), espera de señal de inicio en Pin 4 (`LOW` con debounce y bloqueo hasta soltar) y corte de seguridad a los `5 s` sin flujo.
- Códigos asignados en inventario: **`"07"` (Cafe)**, **`"08"` (ChocoCal)**, **`"09"` (Aromatica)**.

### Módulo de Pagos (`src/pagos.cpp`)
- Ya implementado y funcional con monedas simuladas (`B1` / tecla `1` = `+$500`, `B2` / tecla `2` = `+$1000`) y devolución de cambio visual/sonora en los LEDs `74HC595` y buzzer.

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

## 5. Comandos PlatformIO (Entornos de Prueba y Producción)

```bash
# Producción (todo real: Sólidos y Líquidos reales)
pio run -e uno -t upload

# Solo Interfaz/Pagos (Sólidos y Líquidos simulados en LCD/Serial)
pio run -e solo_interfaz -t upload

# Prueba de Sólidos real (Líquidos simulado)
pio run -e prueba_solidos -t upload

# Prueba de Líquidos real (Sólidos simulado)
pio run -e prueba_liquidos -t upload

# Compilar los 4 entornos
pio run -e uno -e solo_interfaz -e prueba_solidos -e prueba_liquidos

# Abrir monitor serie (115200 baud)
pio device monitor
```
