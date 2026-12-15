# Documentación Técnica y Electrónica del Sistema — DualVend

**Plataforma:** Arduino Uno R3 (ATmega328P @ 16 MHz, arquitectura AVR de 8 bits)  
**Uso de memoria compilado (`uno`):** `794 B` SRAM (`38.8%` de `2048 B`) | `23098 B` Flash (`71.6%` de `32256 B`)  
**Alcance del documento:** Descripción fiel del funcionamiento real del hardware y del firmware en `src/`, enfocada en arquitectura electrónica, lógica secuencial/combinacional (FSM), procesamiento discreto de señales, cálculo integro-diferencial y estructuras matriciales.

---

## 1. Arquitectura Electrónica y de Hardware

DualVend consolida en **un único microcontrolador ATmega328P** tres subsistemas (Interfaz/Pagos, Sólidos y Líquidos) mediante multiplexación por bus I²C y expansión de salidas digitales en serie.

### 1.1 Mapa de Pines y Periféricos

| Pin Arduino | Puerto AVR / Recurso | Subsistema | Dirección / Modo | Función Electrónica |
| :--- | :--- | :--- | :--- | :--- |
| `0 (RX)`, `1 (TX)` | USART0 | Sistema | Serial `115200` | Depuración y telemetría |
| `2` | `INT0` (Interrupción ext.) | Líquidos | `INPUT_PULLUP` (`RISING`) | Lectura de pulsos del caudalímetro |
| `3` | `OC2B` (`Timer2` PWM) | Interfaz | `OUTPUT` (`tone()`) | Buzzer pasivo (frecuencias audibles) |
| `4` | Digital libre | — | — | No usado en integración |
| `5` | Digital | Interfaz | `INPUT_PULLUP` | `B3`: Cancelar / Devolución / Parada de emergencia |
| `6` | Digital | Interfaz | `INPUT_PULLUP` | `B1`: Siguiente producto / `+$500` |
| `7` | Digital | Líquidos | `OUTPUT` (activo `LOW`) | Relé de bomba peristáltica (inicia en `HIGH`) |
| `8` | Digital | Interfaz | `INPUT_PULLUP` | `B2`: Confirmar / Pagar / `+$1000` |
| `9` | `OC1A` (`Timer1` PWM) | Sólidos | `OUTPUT` (`analogWrite`) | `MOTOR_2`: Espiral producto `"02"` (Choclito) |
| `10` | Digital | Sólidos | `INPUT` (`pulseIn`) | `ECHO` del sensor ultrasónico HC-SR04 |
| `11` | `OC2A` (`Timer2` PWM) | Sólidos | `OUTPUT` (`analogWrite`) | `MOTOR_1`: Espiral producto `"01"` (Galletas) |
| `12` | Digital | Sólidos | `OUTPUT` | `TRIG` del sensor ultrasónico HC-SR04 |
| `13`, `A3` | Digitales libres | — | — | Disponibles para expansión |
| `A0`, `A1`, `A2` | Digitales | Interfaz | `OUTPUT` (`shiftOut`) | `DS`, `SHCP`, `STCP` hacia `2× SN74HC595N` |
| `A4`, `A5` | `TWI` (`SDA`, `SCL`) | Interfaz | Bus I²C | LCD 20×4 (`0x27`) + Teclado 4×4 `PCF8574` (`0x20`) |

### 1.2 Bus I²C Compartido y Tolerancia a Fallos (`src/main.cpp:78-79`, `src/interfaz/entrada.cpp:57-81`)
- Dos dispositivos comparten las líneas `A4 (SDA)` y `A5 (SCL)` con direcciones distintas: pantalla LCD (`0x27`) y expansor I/O `PCF8574` (`0x20`) para el teclado matricial.
- Se habilita `Wire.setWireTimeout(25000, true)` (`25 ms` con reinicio automático del bus) para evitar que una desconexión o ruido eléctrico en el bus I²C bloquee indefinidamente el `loop()` del microcontrolador.
- Durante `iniciarEntradas()`, se realiza un sondeo ACK en `0x20`; si el expansor no responde, `tecladoI2CDisponible` queda en `false` y el sistema degrada elegantemente operando solo con los 3 pulsadores físicos.

### 1.3 Expansión de Salidas con `2× SN74HC595N` en Cascada (`src/interfaz/indicadores.cpp:4-32`)
Para controlar **11 LEDs** (9 de producto + 2 de devolución) usando solo **3 pines** (`A0=DS`, `A1=SHCP`, `A2=STCP`), se encadenan dos registros de desplazamiento de 8 bits (`QH'` del SR1 conectado a `SER` del SR2).

El estado se mantiene en una variable espejo de 16 bits (`static uint16_t estadoLeds`), aplicando la máscara `0x07FFU` (11 bits activos):

```text
Bit:  15..11 |  10   |   9   |  8   |  7   |  6   |  5   |  4   |  3   |  2   |  1   |  0
Pin:  Libres | SR2Q2 | SR2Q1 |SR2Q0 |SR1Q7 |SR1Q6 |SR1Q5 |SR1Q4 |SR1Q3 |SR1Q2 |SR1Q1 |SR1Q0
Uso:    —    | $1000 | $500  | "09" | "08" | "07" | "06" | "05" | "04" | "03" | "02" | "01"
```

En `actualizarRegistro()` se baja `STCP` (`PIN_SR_LATCH = LOW`), se envían primero los 8 bits altos (`estadoLeds >> 8` para `SR2`) y luego los 8 bits bajos (`estadoLeds & 0xFF` para `SR1`) con `MSBFIRST`, y finalmente se genera el flanco de subida en `STCP` para transferir los datos al registro de salida sin parpadeos intermedios.

### 1.4 Etapa de Potencia y Conflicto Hardware de `Timer2`
- **Relé de bomba (`PIN_RELE = 7`):** Módulo optoacoplado con disparo en bajo (`LOW = encendido`). En `iniciarLiquidos()` (`src/liquidos.cpp:99-100`) se escribe `HIGH` **antes** de configurar `pinMode(PIN_RELE, OUTPUT)` para evitar un pulso espurio de encendido durante el arranque del Arduino.
- **Conflicto `Timer2` entre Pin `3` y Pin `11` (`src/solidos.cpp:195`):** En el ATmega328P, `tone()` sobre el Pin `3` (`OC2B`) y `analogWrite()` sobre el Pin `11` (`OC2A` — `MOTOR_1`) comparten el temporizador de 8 bits **`Timer2`**. Si `tone()` deja activo el timer, puede alterar el PWM del Motor 1; por eso en el modo de prueba `*99#` se invoca explícitamente `iniciarSonido()` (`noTone(PIN_BUZZER)`) antes de excitar `PIN_MOTOR_1`.

### 1.5 Gestión de Memoria en AVR (2 KB SRAM)
Todas las cadenas constantes de interfaz (`F("...")`), formatos (`snprintf_P(..., PSTR(...))`) y las tablas del Easter egg (`MELODIA_FREQ`, `MELODIA_DUR`, `PATRONES_LED` en `src/interfaz/sonido.cpp:67-108`) residen en memoria de programa (**Flash** mediante `PROGMEM` y lectura con `pgm_read_word()`), manteniendo el consumo de SRAM en `794 B` (`38.8%`).

---

## 2. Diseño Secuencial y Combinacional — Máquina de Estados Finitos (FSM)

El firmware implementa una **FSM jerárquica híbrida (Mealy/Moore)** donde las transiciones dependen tanto del estado actual como de los eventos discretos de entrada, y las salidas se actualizan en las transiciones y dentro de los sub-estados.

Formalmente, la máquina principal se define como $M = (Q, \Sigma, \Omega, \delta, \lambda, q_0)$:
- **Conjunto de estados ($Q$):** `MODO_BIENVENIDA` ($q_0$), `MODO_SELECCION`, `MODO_COBRO`, `MODO_ENTREGA` (`src/tipos.h:15-20`).
- **Sub-FSM interna en `MODO_SELECCION` (`src/seleccion.cpp:8-11`):** `SUBMODO_CATALOGO` y `SUBMODO_PREGUNTA_CARRITO`.
- **Modos de servicio asíncronos (`src/main.cpp:19-51, 120-152`):** `*99#` (prueba motores), `*88#` (prueba líquidos), `*77#` (Easter egg).

### 2.1 Diagrama de Estados (FSM Principal y Sub-FSM)

```mermaid
stateDiagram-v2
    [*] --> MODO_BIENVENIDA
    MODO_BIENVENIDA --> MODO_SELECCION : "B1 / B2 / Tecla != 0"
    MODO_SELECCION --> MODO_COBRO : "SELECCION_LISTO_IR_A_PAGOS"
    MODO_COBRO --> MODO_ENTREGA : "PAGO_EXITOSO (saldo >= total y '#')"
    MODO_COBRO --> MODO_BIENVENIDA : "PAGO_CANCELADO"
    MODO_ENTREGA --> MODO_BIENVENIDA : "Fin ejecutarEntregaProductos()"
    MODO_SELECCION --> MODO_BIENVENIDA : "B3 Global (sin saldo)"
    MODO_COBRO --> MODO_BIENVENIDA : "B3 Global (devuelve saldo)"
```

```mermaid
stateDiagram-v2
    [*] --> SUBMODO_CATALOGO
    SUBMODO_CATALOGO --> SUBMODO_PREGUNTA_CARRITO : "B2 o '#' con stock > 0"
    SUBMODO_PREGUNTA_CARRITO --> SUBMODO_CATALOGO : "B1, 'A' o 'B' (+Otro)"
    SUBMODO_PREGUNTA_CARRITO --> [*] : "B2 o '#' (SELECCION_LISTO_IR_A_PAGOS)"
```

### 2.2 Jerarquía de Prioridades y Transiciones (`src/main.cpp:114-235`)

En cada iteración de `loop()`, la evaluación sigue una **prioridad estricta**:
1. **Nivel 1 — Detector combinacional de códigos secretos (`detectarCodigoSecreto()`):** registro de desplazamiento de 4 caracteres (`bufferSecreto[5]`). Si la ventana coincide con `*77#`, `*99#` o `*88#`, limpia carrito/saldo, ejecuta la rutina correspondiente y retorna a `MODO_BIENVENIDA`.
2. **Nivel 2 — Interrupción lógica global (`BOTON_CANCELAR`, Pin 5):** si `modoActual != MODO_BIENVENIDA`, aborta inmediatamente. Si estaba en `MODO_COBRO` con `saldo > 0`, ejecuta `mostrarDevolucionMonedas(saldo)`, reinicia el saldo, vacía el carrito y retorna a `MODO_BIENVENIDA`.
3. **Nivel 3 — Despacho de estado (`switch (modoActual)`):** ejecuta la lógica del estado activo (`BIENVENIDA`, `SELECCION`, `COBRO`, `ENTREGA`).

### 2.3 Lógica Combinacional Asociada
- **Descomposición voraz de cambio (`src/interfaz/indicadores.cpp:93-112`):** dado un monto múltiplo de `$500`, calcula de forma puramente combinacional el número mínimo de monedas:
  $$N_{1000} = \left\lfloor \frac{M}{1000} \right\rfloor, \qquad N_{500} = \left\lfloor \frac{M \bmod 1000}{500} \right\rfloor$$
  y emite $N_{1000}$ pulsos en `SR2 Q2` (`1760 Hz`) seguidos de $N_{500}$ pulsos en `SR2 Q1` (`987 Hz`).
- **Mapeo combinacional de dirección LED:** `BIT_LED_PRODUCTO[indice]` transforma el índice lógico del catálogo (`0..8`) al bit físico en la cadena `74HC595`.

---

## 3. Operaciones Discretas y Adquisición de Señales en Tiempo Real

### 3.1 Filtro Antirrebote Temporal Discreto (`src/interfaz/entrada.cpp:106-152`)
Los pulsadores mecánicos y contactos del teclado presentan rebotes de milisegundos. Tanto `leerPulsador()` como `leerTeclado()` implementan un **filtro de estabilidad temporal por muestreo no bloqueante** con ventana $\tau_{\text{debounce}} = 35\text{ ms}$:
- Si la lectura cruda $x[n]$ difiere de la lectura previa $x[n-1]$, se reinicia la marca de tiempo `ultimoCambio = millis()`.
- Solo cuando $t_{\text{actual}} - t_{\text{cambio}} \ge 35\text{ ms}$ y el nuevo valor difiere del estado estable previo, se valida la transición y se dispara el evento **únicamente en el flanco de bajada** (`HIGH -> LOW` en botones, `'\0' -> tecla` en teclado).

### 3.2 Adquisición por Interrupción Hardware `INT0` y Atomicidad (`src/liquidos.cpp:87-141`)
- El caudalímetro entrega un tren de pulsos digitales al Pin `2` (`INT0`). Cada flanco ascendente (`RISING`) dispara la rutina de interrupción `contarPulso()`, que incrementa `static volatile unsigned long contadorPulsos` (`32 bits`).
- **Por qué se usa sección crítica atómica:** el ATmega328P es un procesador de **8 bits**, por lo que leer un `unsigned long` (4 bytes) requiere 4 instrucciones de carga. Si `INT0` ocurre a mitad de la lectura, se produciría un dato corrupto (*torn read*). Por ello, el código deshabilita interrupciones brevemente alrededor de la copia:
  ```cpp
  noInterrupts();
  unsigned long pulsosActuales = contadorPulsos;
  interrupts();
  ```

### 3.3 Control PWM Escalonado y Lazo Cerrado con HC-SR04 (`src/solidos.cpp:63-160`)
Para los motores DC de snacks (`"01"` Pin 11, `"02"` Pin 9) se aplica modulación por ancho de pulso (PWM de 8 bits, rango `0..255`):
1. **Pulso de arranque (vencimiento de fricción estática):** `VELOCIDAD_ARRANQUE = 150` ($\approx 58.8\%$ de ciclo útil) durante `TIEMPO_ARRANQUE = 200 ms`.
2. **Régimen sostenido:** `VELOCIDAD_MOTOR = 135` ($\approx 52.9\%$ de ciclo útil) por los restantes `1300 ms` hasta completar `TIEMPO_MOTOR = 1500 ms`.
3. **Medición ultrasónica por tiempo de vuelo (`comprobarProducto()`):**
   - Emite un pulso `TRIG` de `10 µs` y mide el ancho del pulso `ECHO` con `pulseIn(PIN_ECHO, HIGH, 30000UL)` (timeout de `30 ms`, equivalente a ~5 m).
   - Calcula la distancia mediante cinemática lineal del sonido ($c \approx 343\text{ m/s} = 0.0343\text{ cm/µs}$, ida y vuelta):
     $$d = \frac{\Delta t_{\text{µs}} \cdot 0.0343}{2}$$
   - Si $0 < d \le 10\text{ cm}$ (`DISTANCIA_MAXIMA`), valida la caída del producto.
4. **Lazo de reintento acotado:** si no detecta caída tras el primer giro, reactiva el motor muestreando el HC-SR04 cada `60 ms` (evitando ecos residuales) hasta detectar el objeto, alcanzar el corte de seguridad `TIEMPO_MAX_REINTENTO = 8000 ms`, o recibir parada de emergencia `B3`.

---

## 4. Cálculo Integro-Diferencial Discreto sobre Señales Adquiridas

### 4.1 Integración Numérica Discreta del Caudal (`src/liquidos.cpp:5, 84-91, 141-166`)
El sensor de flujo genera pulsos cuya frecuencia instantánea $f(t)$ [Hz] es proporcional al caudal volumétrico $Q(t)$ [ml/s] mediante la constante de calibración del sistema $K$:
$$Q(t) = \frac{f(t)}{K}, \qquad K = \text{FACTOR\_CALIBRACION} = 0.9\ \frac{\text{pulsos}}{\text{ml}}$$

El volumen total dispensado $V(t)$ es la integral temporal del caudal:
$$V(t) = \int_{0}^{t} Q(\tau)\,d\tau = \frac{1}{K} \int_{0}^{t} f(\tau)\,d\tau$$

En tiempo discreto, la interrupción hardware `INT0` realiza el conteo exacto de flancos $N(t) = \text{contadorPulsos}$, lo que equivale a una **integración por acumulación discreta**:
$$V[n] = \frac{N[n]}{K} = \frac{\text{pulsosActuales}}{0.9}$$

- **Objetivo actual:** `CANTIDAD_OBJETIVO_ML = 10.0f` ml.
- **Umbral de corte exacto:** el lazo detiene el relé cuando $V[n] \ge 10.0\text{ ml}$, lo cual ocurre exactamente en $N = 9$ pulsos ($9 / 0.9 = 10.0\text{ ml}$).
- **Resolución de cuantización volumétrica:** $\Delta V_{\min} = \frac{1}{K} \approx 1.11\text{ ml/pulso}$.

### 4.2 Análisis Diferencial: Qué Evalúa el Sistema y Qué No
> **Precisión técnica:** El firmware **no calcula ni imprime una derivada numérica explícita** $Q[n] = \frac{\Delta V}{\Delta t}$ (en ml/s o L/min).

Sin embargo, el algoritmo de protección contra operación en seco (`src/liquidos.cpp:144-154`) **evalúa continuamente la condición de derivada nula** ($\Delta N / \Delta t = 0$):
- Cada vez que `pulsosActuales > pulsosAnteriores` ($\Delta N > 0$), actualiza `ultimoTiempoFlujo = millis()`.
- Si $\Delta N = 0$ de forma sostenida durante $\Delta t = t - t_{\text{último flujo}} \ge 5000\text{ ms}$ (`TIEMPO_MAX_SIN_FLUJO`), concluye que $Q(t) = 0$ (tanque vacío o manguera obstruida), desenergiza el relé y retorna `false` para disparar el reembolso.

*(Nota: si se requiriera mostrar caudal instantáneo cada `250 ms`, bastaría calcular `Q_ml_s = ((pulsosActuales - prev) / 0.9f) / 0.25f`. Asimismo, la fórmula del HC-SR04 en `src/solidos.cpp:96` es cinemática lineal $d = v\cdot t/2$, no una operación diferencial ni integral).*

---

## 5. Estructuras Matriciales y Operaciones Vectoriales en Firmware

> **Precisión técnica:** Debido al presupuesto de `2 KB` de SRAM del ATmega328P, no se implementan inversiones ni multiplicaciones de matrices densas; las operaciones matriciales y vectoriales del sistema son de **baja complejidad orientadas a hardware e inventario**:

1. **Matriz de escaneo `4×4` por I²C (`src/interfaz/entrada.cpp:10-15, 83-104`):**
   - El teclado se define como la matriz $T \in \mathbb{C}^{4 \times 4}$ (`teclas[4][4]`).
   - `escanearTeclaI2C()` excita secuencialmente un vector de fila en los bits `P0..P3` del `PCF8574` (`bitClear(mascara, r)`) y lee el vector columna en `P4..P7` (`bitRead(lectura, 4 + c) == 0`). La intersección $(r, c)$ indexa directamente $T_{r,c}$.

2. **Producto punto vectorial en el carrito de compras (`src/inventario.cpp:10-23, 69-75`):**
   - El catálogo de `TOTAL_PRODUCTOS = 9` ítems define dos vectores de longitud $9$: el vector de cantidades seleccionadas $\vec{q} = [q_0, q_1, \dots, q_8]^T$ (`enCarrito`) y el vector de precios unitarios $\vec{p} = [p_0, p_1, \dots, p_8]^T$ (`precio`).
   - `calcularTotalCarrito()` ejecuta el producto escalar:
     $$T_{\text{pagar}} = \vec{q} \cdot \vec{p} = \sum_{i=0}^{8} q_i \cdot p_i$$

3. **Vectores de mapeo y tablas en Flash (`PROGMEM`):**
   - `BIT_LED_PRODUCTO[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8}` (`src/interfaz/indicadores.cpp:22`) mapea índices de producto a bits del registro de desplazamiento.
   - `MELODIA_FREQ[]`, `MELODIA_DUR[]` y `PATRONES_LED[]` (`src/interfaz/sonido.cpp:67-108`) almacenan secuencias discretas de frecuencia/tiempo y máscaras de 16 bits en memoria Flash.

---

## 6. Flujo End-to-End, Tolerancia a Fallas y Diagnóstico

### 6.1 Ciclo Completo de Operación y Reembolso ante Fallos
1. **Selección (`MODO_SELECCION`):** El usuario navega con `B1`/`A`/`B` o digita códigos de 2 dígitos (`"01"`–`"06"` sólidos, `"07"`–`"09"` líquidos). Puede agregar múltiples unidades/categorías al carrito mixto (`stock` verificado en `agregarAlCarrito()`).
2. **Cobro (`MODO_COBRO`):** Acumula `+$500` (`B1`/`1`) y `+$1000` (`B2`/`2`). Al pulsar `#` con `saldoIngresado >= totalACobrar`, devuelve el excedente en LEDs (`SR2 Q2`/`Q1`) y tonos diferenciados.
3. **Entrega con tolerancia a fallas (`MODO_ENTREGA` — `src/main.cpp:54-119`):**
   - Para cada unidad en carrito, enciende su LED en el `74HC595` y llama `dispensarSolido()` o `dispensarLiquido()`.
   - Si retorna `true`: incrementa `entregadas` y anima el LED (`600 ms`).
   - **Si retorna `false`** (atasco tras `8 s` en sólidos, falta de flujo tras `5 s` en líquidos, o parada de emergencia `B3`): apaga el LED, suena error, muestra `Devolviendo $<precio>` en LCD, ejecuta **`mostrarDevolucionMonedas(p->precio)`** y **no descuenta esa unidad del stock** (`p->enCarrito = entregadas`).
   - Solo si `totalEntregados > 0` reproduce `sonarEntrega()` y muestra el mensaje de agradecimiento.

### 6.2 Modos de Diagnóstico y Entornos de Compilación
- **Códigos secretos desde cualquier estado (`src/main.cpp:27-51, 120-152`):**
  - `*99#`: Prueba de motores DC (`B1`=M1, `B2`=M2, `A`/`B` ajustan PWM ±15, `C` alterna `255`/`135`, `B3` sale).
  - `*88#`: Prueba hidráulica (`B1`=bomba manual, `B2`=test automático de `10 ml`, `C`=reset pulsos, `B3` sale).
  - `*77#`: Easter egg audiovisual (`DualVend Party` con `2×74HC595` y buzzer).
- **Entornos PlatformIO (`platformio.ini`):**
  - `uno`: firmware completo de producción (actuadores reales).
  - `solo_interfaz`: define `SIMULAR_SOLIDOS` y `SIMULAR_LIQUIDOS` para pruebas sin etapa de potencia.
  - `prueba_solidos` / `prueba_liquidos`: aísla un subsistema real manteniendo el otro simulado.
