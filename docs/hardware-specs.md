# Especificación de Componentes Físicos y Hardware — DualVend

Este documento detalla la lista de componentes, especificaciones técnicas, conexionado eléctrico y requerimientos de alimentación para el sistema DualVend, diferenciando entre la fase actual de pruebas de interfaz y las fases de expansión física.

---

## 1. Componentes Actuales (Fase de Pruebas de Interfaz y Lógica)

### 1.1. Unidad de Control Principal
- **Componente:** Arduino Uno R3 (o clon compatible ATmega328P).
- **Especificaciones:**
  - Microcontrolador: ATmega328P a 16 MHz.
  - Memoria: 32 KB Flash (0.5 KB reservados para bootloader), 2 KB SRAM, 1 KB EEPROM.
  - Tensión de operación: 5V DC.
  - Alimentación recomendada: 7V a 12V DC (vía Jack DC) o 5V vía USB.

### 1.2. Módulo de Pantalla
- **Componente:** Pantalla LCD Alfanumérica **20x4** con adaptador I2C (`PCF8574`).
- **Especificaciones:**
  - Formato: 20 caracteres por línea, 4 líneas.
  - Dirección I2C: `0x27`.
  - Pines de conexión:
    - **VCC:** 5V de Arduino.
    - **GND:** GND de Arduino.
    - **SDA:** Pin analógico **A4** (Arduino Uno).
    - **SCL:** Pin analógico **A5** (Arduino Uno).

### 1.3. Dispositivos de Entrada Físicos, Buzzer e Indicadores LED
- **Pulsadores (3 físicos obligatorios con `INPUT_PULLUP` a GND):**
  - **Pin 6 (Botón 1 — Siguiente / +$500):**
    - En bienvenida: Iniciar compra.
    - En catálogo: Siguiente producto / en carrito: Agregar otro.
    - En cobro: Simular ingreso de moneda **+$500**.
  - **Pin 8 (Botón 2 — OK / +$1000):**
    - En bienvenida: Iniciar compra.
    - En catálogo: Agregar al carrito / en carrito: Ir a pagar.
    - En cobro: Simular ingreso de moneda **+$1000**.
  - **Pin 5 (Botón 3 — Cancelar / Devolución):** Cancelación global y devolución de dinero en cualquier momento previo a la entrega.
- **Buzzer Pasivo:**
  - **Pin 3 (PWM / `tone()`):** Genera retroalimentación sonora interactiva y frecuencias diferenciadas para devolución de monedas (`$500` y `$1000`).
- **Indicadores LED vía 2× `74HC595` en cascada (`A0=DS`, `A1=SHCP`, `A2=STCP`):**
  - **SR1 `Q0–Q5`:** 6 LEDs indicadores de productos sólidos (`01`–`06`), iluminan en selección y parpadean en entrega.
  - **SR1 `Q6–Q7`, SR2 `Q0`:** 3 LEDs indicadores de bebidas calientes (`07`–`09`), iluminan en selección y parpadean en entrega.
  - **SR2 `Q1–Q2`:** 2 LEDs de devolución de monedas (`$500` naranja, `$1000` rojo).
- **Pines reservados:**
  - **Pines 2, 4 y 7:** Líquidos (`2` = caudalímetro `INT0`, `7` = relé bomba activo en `LOW`, `4` = señal de inicio `INPUT_PULLUP`, activo en `LOW`).
  - **Pines 9, 10, 11, 12, 13 y A3:** Sólidos (`11=MOTOR_1`, `9=MOTOR_2`, `13=LED_1`, `A3=LED_2`, `12=TRIG`, `10=ECHO`).

---

## 2. Teclado Matricial 4x4 (Bus I2C)

Para marcación directa del código de 2 dígitos de cada producto (`"01"` a `"09"`):

- **Bus compartido:** Conectado mediante expansor **`PCF8574`** en paralelo al bus I2C (**A4 SDA / A5 SCL**) en la dirección **`0x20`** (`R1..R4 -> P0..P3`, `C1..C4 -> P4..P7`).
- El driver `leerTeclado()` en `src/interfaz/entrada.cpp` opera por I2C sin ocupar pines digitales del Arduino y hace fallback automático si el módulo no está conectado.

---

## 3. Componentes para Integración por Módulo

### 3.1. Subsistema de Entrega de Sólidos (Snacks)
- Pines asignados: **`11` (`MOTOR_1` PWM), `9` (`MOTOR_2` PWM), `13` (`LED_1`), `A3` (`LED_2`), `12` (`TRIG`), `10` (`ECHO`)**.
- Códigos `"01"`–`"02"` activan `MOTOR_1`/`MOTOR_2`, `"03"`–`"04"` activan `LED_1`/`LED_2` y `"05"`–`"06"` usan los LEDs del `74HC595` (`src/solidos.cpp`).

### 3.2. Subsistema de Entrega de Líquidos (Bebidas)
- Pines asignados: **`2` (`INT0` caudalímetro)**, **`7` (relé de bomba, activo en `LOW`)** y **`4` (señal de inicio `INPUT_PULLUP`, activo en `LOW`)**.
- Códigos `"07"` a `"09"` en `src/liquidos.cpp` (dosificación `30 ml` a `5.88 pulsos/ml` con espera de señal de inicio en Pin 4 y corte de seguridad a los `5 s` sin flujo).

### 3.3. Subsistema de Pagos
- Simulación con Botón 1 (`+$500`), Botón 2 (`+$1000`) y 2 LEDs de devolución (`SR2 Q1–Q2`).

---

## 4. Cuadro Resumen de Pines — Arduino Uno

| Pin Arduino Uno | Función Actual | Función Futura / Compartida |
| :--- | :--- | :--- |
| **0 (RX)** | Programación / Monitor Serie | Monitor Serie (`115200`) |
| **1 (TX)** | Programación / Monitor Serie | Monitor Serie (`115200`) |
| **2 (INT0)** | *Reservado Líquidos* | Señal de pulsos del caudalímetro (Líquidos) |
| **3 (PWM)** | Buzzer pasivo (`tone()`) | Audio interactivo y frecuencias de devolución |
| **4** | **Líquidos** | Señal de inicio / disparo (`INPUT_PULLUP`, activo en `LOW`) |
| **5** | Botón 3: Cancelar / Devolución | Devolución de dinero en cualquier momento |
| **6** | Botón 1: Siguiente / +$500 | Navegación e ingreso de moneda $500 |
| **7** | **Líquidos** | Relé de bomba (activo en `LOW`) |
| **8** | Botón 2: OK / +$1000 | Confirmar / pagar e ingreso de moneda $1000 |
| **9, 11** | **Sólidos** | Motores DC PWM (`11=MOTOR_1`, `9=MOTOR_2`) |
| **10, 12** | **Sólidos** | Sensor ultrasónico HC-SR04 (`12=TRIG`, `10=ECHO`) |
| **13, A3** | **Sólidos** | LEDs simuladores de motor (`13=LED_1`, `A3=LED_2`) |
| **A0-A2** | Bus LEDs (`2×74HC595`) | 9 LEDs producto + 2 LEDs devolución monedas |
| **A4 (SDA)** | Bus I2C (LCD `0x27` + Teclado `0x20`) | Bus compartido pantalla y teclado |
| **A5 (SCL)** | Bus I2C (LCD `0x27` + Teclado `0x20`) | Bus compartido pantalla y teclado |
| **5V / GND** | Alimentación lógica | Común para pantalla, teclado, 74HC595, buzzer y botones |

