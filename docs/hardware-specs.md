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
- **Componente:** Pantalla LCD Alfanumérica 16x2 con adaptador I2C.
- **Especificaciones:**
  - Formato: 16 caracteres por línea, 2 líneas.
  - Controlador LCD: HD44780 (o compatible).
  - Mochila adaptadora I2C: Basada en expansor PCF8574 (o mochila Adafruit MCP23008).
  - Dirección I2C: `0x27` o `0x3F` en módulos físicos reales; `0x20` / `0x00` en Tinkercad.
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
  - **Pines 2, 4 y 7:** Vacíos y reservados para Líquidos (`4` = activación de dispensado, `2` = caudalímetro `INT0`).
  - **Pines 9, 10, 11, 12, 13 y A3:** Libres para actuadores y sensores de Sólidos.

---

## 2. Teclado Matricial 4x4 (Reservado en Bus I2C)

Para marcación directa del código de 2 dígitos de cada producto (ej. `"01"` a `"09"`):

- **Bus compartido:** El teclado matricial 4x4 se integrará mediante un expansor **`PCF8574`** conectado en paralelo al mismo bus I2C de la LCD (**A4 SDA / A5 SCL**) con una dirección distinta a `0x27` (por ejemplo `0x20` o `0x21`).
- En esta rama de simulación con 3 botones y LEDs, el driver `leerTeclado()` queda preparado sin ocupar pines digitales.

---

## 3. Componentes para Fases Futuras (Dispensación y Pagos Físicos)

### 3.1. Subsistema de Entrega de Sólidos (Snacks)
...

### 3.2. Subsistema de Entrega de Líquidos (Bebidas)
...

### 3.3. Subsistema de Monedero y Tarjetas Sin Contacto
- **Lector NFC / RFID:** ...
- **Monedero electrónico multimoneda:** ...

---

## 4. Cuadro Resumen de Pines — Arduino Uno

| Pin Arduino Uno | Función Actual | Función Futura / Compartida |
| :--- | :--- | :--- |
| **0 (RX)** | Programación / Monitor Serie | Comunicación Serial inter-módulos |
| **1 (TX)** | Programación / Monitor Serie | Comunicación Serial inter-módulos |
| **2 (INT0)** | *Reservado Líquidos* | Señal de pulsos del caudalímetro (Líquidos) |
| **3 (PWM)** | Buzzer pasivo (`tone()`) | Audio interactivo y frecuencias de devolución |
| **4** | *Reservado Líquidos* | Señal de activación de dispensado (Líquidos) |
| **5** | Botón 3: Cancelar / Devolución | Devolución de dinero en cualquier momento |
| **6** | Botón 1: Siguiente / +$500 | Navegación e ingreso de moneda $500 |
| **7** | *Reservado Líquidos* | Control / sensor adicional de Líquidos |
| **8** | Botón 2: OK / +$1000 | Confirmar / pagar e ingreso de moneda $1000 |
| **9-13, A3** | *Libres (6 pines)* | Actuadores reales y sensores de Sólidos |
| **A0-A2** | Bus LEDs (`2×74HC595`) | 9 LEDs producto + 2 LEDs devolución monedas |
| **A4 (SDA)** | Bus I2C: Pantalla LCD 20x4 | Bus I2C compartido (LCD `0x27` + Teclado `0x20`) |
| **A5 (SCL)** | Bus I2C: Pantalla LCD 20x4 | Bus I2C compartido (LCD `0x27` + Teclado `0x20`) |
| **5V / GND** | Alimentación lógica | Común para pantalla, buzzer y pulsadores |

