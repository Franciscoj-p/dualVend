# Guion por Módulos y Análisis Exacto del Código — DualVend

Documento de apoyo para los 6 integrantes del **Grupo 2** en la sustentación final de **Taller de Ingeniería II** (15 de diciembre de 2026). Combina el **guion hablado por módulo** (alineado al informe y al prototipo físico real) con los **fragmentos exactos de código** que evidencian los Resultados de Aprendizaje **RA 1.2 (FSM)**, **RA 1.3 (Matrices)** y **RA 1.4 (Cálculo integro-diferencial)**.

---

## Parte 1 — Guion Hablado por Módulos (Basado en el Informe y Hardware Real)

### 1.1 Apertura — Identidad, Diseño Exterior y Trabajo en Equipo (~5–6 min)
> **Quién habla:** 1 integrante (coordinación general / presentación).

*"Buenos días profesor y compañeros. Somos el Grupo 2 y presentamos **DualVend**, una máquina expendedora híbrida que integra en un solo sistema el despacho de comestibles empacados y bebidas dosificadas.*

*El nombre **DualVend** nace de 'Dual' —por su arquitectura híbrida de sólidos y líquidos— y 'Vend' de vending machine. En la fase de concepción definimos cuatro criterios de diseño exterior: ergonomía en la franja de interacción, visibilidad de productos, separación física entre la zona húmeda y la electrónica, y seguridad en la entrega. Para esta entrega materializamos la estructura en un **prototipo funcional con caja de cartón reciclado**, manteniendo esa misma distribución espacial.*

*Para trabajar en paralelo, dividimos el equipo en tres subgrupos con contratos de software y asignación estricta de pines: **Subgrupo 01** (Juan Francisco y Juan Eduardo) encargado de interfaz, pagos y la lógica central; **Subgrupo 02** (Andres Ramirez y Samuel Garces) encargado del módulo de sólidos; y **Subgrupo 03** (Andres Ceron y Cristian Cuellar) encargado del módulo de líquidos. Todo el firmware se desarrolló en C++ con PlatformIO bajo el patrón 'Director de Orquesta' en `main.cpp`, logrando integrar todo en **un solo Arduino Uno R3**."*

---

### 1.2 Subgrupo 01 — Módulo de Interfaz, Pagos y Lógica Central FSM (~5 min)
> **Quiénes hablan:** Juan Francisco Popo y Juan Eduardo Sanipatin.

*"El Módulo 01 concentra la interacción con el usuario y la coordinación general del sistema. En hardware, optimizamos al máximo los pines del Arduino Uno:*
- *Por el **bus I2C** (`A4` SDA y `A5` SCL) conectamos en paralelo la **pantalla LCD 20×4** (`0x27`) y el **teclado matricial 4×4** mediante expansor `PCF8574` (`0x20`), usando solo 2 pines para ambos periféricos.*
- *Con **dos registros de desplazamiento `SN74HC595N` en cascada** (pines `A0`, `A1`, `A2`) controlamos **11 LEDs activos**: 9 LEDs que iluminan el producto seleccionado o parpadean al entregarlo (`01`–`06` sólidos y `07`–`09` líquidos), más 2 LEDs dedicados para simular la devolución de cambio (`$500` naranja y `$1000` rojo).*
- *Complementamos con **3 pulsadores físicos** con `INPUT_PULLUP` y antirrebote de `35 ms`: Botón 1 (Pin 6) para avanzar o sumar `$500`, Botón 2 (Pin 8) para confirmar o sumar `$1000`, y Botón 3 (Pin 5) como **botón global de cancelación y parada de emergencia**, además de un **buzzer pasivo** en el Pin 3.*

*A diferencia de la propuesta inicial del informe, en este prototipo **no se integró el lector RFID/NFC ni el monedero físico**, priorizando la estabilidad del flujo por pulsadores y teclado como pide la especificación mínima.*

*La lógica central en `main.cpp` funciona como una **Máquina de Estados Finitos (FSM)** de 4 estados: `MODO_BIENVENIDA`, `MODO_SELECCION`, `MODO_COBRO` y `MODO_ENTREGA`. El usuario puede armar un **carrito mixto** combinando sólidos y líquidos; al confirmar, pasa a `MODO_COBRO`, acumula saldo en pasos de `$500` y `$1000`, y si hay excedente el sistema calcula el cambio exacto y lo devuelve con destellos y frecuencias diferenciadas (`1760 Hz` para `$1000` y `987 Hz` para `$500`). Si presiona `B3` en cualquier momento previo a la entrega, la FSM cancela, devuelve el saldo ingresado y vuelve a bienvenida. Además, si en `MODO_ENTREGA` falla algún sólido o líquido (atasco, falta de flujo o parada `B3`), `ejecutarEntregaProductos()` reembolsa automáticamente el valor de ese producto por LEDs y buzzer sin descontar su stock."*

---

### 1.3 Subgrupo 02 — Módulo de Empaquetados / Sólidos (~4 min)
> **Quiénes hablan:** Andres Felipe Ramirez y Samuel Felipe Garces.

*"El Módulo 02 se encarga de la entrega de productos sólidos empacados, usando los pines `9, 10, 11 y 12`.*

*En el catálogo completo tenemos los 6 sólidos exigidos por la especificación: los códigos **`01` (Galletas)** y **`02` (Choclito)** operan con **dos motores DC reales** conectados por PWM a los pines `11` y `9`, mientras que los códigos **`03` (Chocolate)**, **`04` (Mani)**, **`05` (Torta)** y **`06` (Gomitas)** se simulan visualmente mediante sus LEDs dedicados en el `74HC595` (`SR1 Q2–Q5`).*

*Para mover las espirales sin que el motor se quede pegado por fricción ni gire demasiado rápido, implementamos un **arranque escalonado por PWM**: primero aplicamos un pulso de `150` durante `200 ms` para vencer la inercia inicial y luego bajamos a `135` hasta completar `1.5 segundos`.*

*En el informe inicial habíamos planteado microswitches para contar vueltas, pero en la implementación real los reemplazamos por un **sensor ultrasónico HC-SR04** (pines `12 TRIG` y `10 ECHO`) ubicado en la zona de caída. Esto es superior porque verifica que el paquete **realmente cayó** (distancia `<= 10 cm`) y no solo que el motor giró. Si tras el primer giro el sensor no detecta caída, entra en reintento automático leyendo cada `60 ms` hasta detectar el producto, con un **corte de seguridad a los 8 segundos** y parada inmediata con `B3`. Además, implementamos el código de servicio `*99#` para probar motores y PWM en vivo, cuidando liberar el `Timer2` del buzzer para no interferir con el PWM del pin 11."*

---

### 1.4 Subgrupo 03 — Módulo de Líquidos (~4 min)
> **Quiénes hablan:** Andres Felipe Ceron y Cristian Andres Cuellar.

*"El Módulo 03 gestiona el despacho de los 3 productos líquidos del catálogo: **`07` (Agua)**, **`08` (ChocoCal)** y **`09` (Aromatica)**, utilizando los pines `2` y `7`.*

*En la maqueta real montamos una **bomba peristáltica** accionada mediante un **módulo relé** en el Pin `7` (activo en `LOW`, inicializado de forma segura en `HIGH`) y un **sensor de flujo (caudalímetro)** conectado al Pin `2` (`INT0`). Para esta demostración en estructura de cartón trabajamos con agua a temperatura ambiente y un volumen objetivo de **`30 ml`**, sin electroválvula adicional ni resistencia calefactora.*

*El control volumétrico funciona por **interrupción hardware (`RISING`)** en `INT0`: cada pulso del caudalímetro incrementa `contadorPulsos` en la ISR `contarPulso()`. Usando el factor de calibración de `5.88 pulsos/ml`, el firmware convierte continuamente los pulsos acumulados en mililitros e imprime el progreso en la LCD cada `250 ms`. Al alcanzar los `30 ml` (~177 pulsos), apaga el relé de inmediato.*

*Como protecciones, realizamos lecturas atómicas deshabilitando interrupciones brevemente, permitimos parada de emergencia con `B3` y pusimos un **temporizador de seguridad de 5 segundos sin flujo**: si el contador de pulsos deja de aumentar durante 5 segundos (por tanque vacío o manguera obstruida), la bomba se apaga automáticamente. También contamos con el modo de diagnóstico `*88#` para purgar o verificar pulsos en tiempo real."*

---

## Parte 2 — Anexo Técnico Exacto del Código

### 2.1 Máquina de Estados Finitos (FSM) — RA 1.2

#### Ubicación en el código
- Definición de estados y resultados: `src/tipos.h:15-34`
- FSM principal y cancelación global: `src/main.cpp:15-51` y `114-235`
- Sub-FSM de selección: `src/seleccion.cpp:8-17` y `80-175`
- Lógica del estado de cobro: `src/pagos.cpp:53-104`

#### Tabla de Estados
| Nivel | Estado / Enum | Significado | Archivo y líneas |
| :--- | :--- | :--- | :--- |
| Principal | `MODO_BIENVENIDA` | Reposo, muestra pantalla inicial de DualVend | `src/tipos.h:16`, `src/main.cpp:188-203` |
| Principal | `MODO_SELECCION` | Navegación por catálogo y armado de carrito | `src/tipos.h:17`, `src/main.cpp:206-211` |
| Principal | `MODO_COBRO` | Recepción de monedas simuladas (`+$500`, `+$1000`) | `src/tipos.h:18`, `src/main.cpp:214-226` |
| Principal | `MODO_ENTREGA` | Dispensado físico secuencial del carrito y descuento de stock | `src/tipos.h:19`, `src/main.cpp:229-233` |
| Sub-FSM | `SUBMODO_CATALOGO` | Exploración por botones/código y botón Agregar | `src/seleccion.cpp:9, 82-154` |
| Sub-FSM | `SUBMODO_PREGUNTA_CARRITO` | Resumen de ítems/total: elegir agregar otro o ir a pagar | `src/seleccion.cpp:10, 156-169` |
| Servicio | `*99#`, `*88#`, `*77#` | Modos bloqueantes de prueba motores, prueba líquidos y Easter egg | `src/main.cpp:19-51, 120-152` |

#### Tabla de Entradas y Salidas
| Tipo | Señal / Componente | Función en la FSM | Archivo |
| :--- | :--- | :--- | :--- |
| **Entrada** | `B1` (`BOTON_SIG_500`, Pin 6) | Iniciar, avanzar producto, agregar otro, `+$500` | `src/interfaz/entrada.cpp:26, 143` |
| **Entrada** | `B2` (`BOTON_OK_1000`, Pin 8) | Iniciar, agregar al carrito, ir a pagar, `+$1000` | `src/interfaz/entrada.cpp:27, 144` |
| **Entrada** | `B3` (`BOTON_CANCELAR`, Pin 5) | Cancelación global / devolución / parada de emergencia | `src/interfaz/entrada.cpp:28, 145, 154` |
| **Entrada** | Teclado 4×4 I2C (`0x20`) | Dígitos `0..9`, `A/B` nav, `C/*` borrar, `#` OK/pagar, códigos `*xx#` | `src/interfaz/entrada.cpp:10-15, 106-128` |
| **Entrada** | HC-SR04 (`ECHO` Pin 10) | Confirma caída de sólido (`distancia <= 10 cm`) | `src/solidos.cpp:60, 79-112` |
| **Entrada** | Caudalímetro (`INT0` Pin 2) | Pulsos proporcionales al flujo (`5.88 pulsos/ml`) | `src/liquidos.cpp:80, 89-91` |
| **Salida** | LCD 20×4 I2C (`0x27`) | Mensajes de estado, carrito, cobro, progreso en ml | `src/interfaz/pantalla.cpp:6-59` |
| **Salida** | `2× 74HC595` (`A0, A1, A2`) | 9 LEDs de producto + 2 LEDs de devolución (`$500`, `$1000`) | `src/interfaz/indicadores.cpp:5-24` |
| **Salida** | Buzzer pasivo (Pin 3) | Click, aceptado, error, moneda, entrega y devolución | `src/interfaz/sonido.cpp:6-47` |
| **Salida** | Motores DC PWM (Pines 11, 9) | Accionamiento de espirales `"01"` y `"02"` | `src/solidos.cpp:57-58, 114-160` |
| **Salida** | Relé bomba (Pin 7, activo `LOW`) | Activación/corte de bomba peristáltica (`"07"`–`"09"`) | `src/liquidos.cpp:81, 93-95, 126` |

#### Tabla de Condiciones de Transición (FSM Principal)
| Estado Actual | Evento / Condición | Acción / Salida | Estado Siguiente |
| :--- | :--- | :--- | :--- |
| Cualquiera (`!= BIENVENIDA`) | `boton == BOTON_CANCELAR` (`B3`) | Apaga LEDs, suena error; si `MODO_COBRO && saldo > 0` devuelve monedas con LEDs/buzzer; vacía carrito | `MODO_BIENVENIDA` |
| Cualquiera | Tecla completa `*99#`, `*88#` o `*77#` | Limpia carrito/saldo y ejecuta modo diagnóstico o Easter egg | `MODO_BIENVENIDA` |
| `MODO_BIENVENIDA` | `B1`, `B2` o `tecla != '\0'` | `sonarAceptado()`, `vaciarCarrito()`, `iniciarSeleccion()` | `MODO_SELECCION` |
| `MODO_SELECCION` | `procesarSeleccion() == SELECCION_LISTO_IR_A_PAGOS` | `iniciarPago(calcularTotalCarrito())` | `MODO_COBRO` |
| `MODO_COBRO` | `procesarPago() == PAGO_EXITOSO` (`saldo >= total` y `#`) | Muestra cambio (si `cambio > 0`) con `mostrarDevolucionMonedas()`, resetea saldo | `MODO_ENTREGA` |
| `MODO_COBRO` | `procesarPago() == PAGO_CANCELADO` | Apaga LEDs, vacía carrito, reinicia saldo | `MODO_BIENVENIDA` |
| `MODO_ENTREGA` | Fin de `ejecutarEntregaProductos()` (`src/main.cpp:54-118`) | Dispensa cada ítem; si entrega, anima LED y descuenta stock; si falla, reembolsa `p->precio` con `mostrarDevolucionMonedas()` sin descontar stock | `MODO_BIENVENIDA` |

#### Fragmento exacto — Estados (`src/tipos.h:14-34`)
```cpp
// Estados generales de la máquina de estados finitos (FSM en main.cpp)
enum Modo {
  MODO_BIENVENIDA,   // Pantalla de espera / reposo
  MODO_SELECCION,    // Módulo Selección: cliente navega y elige productos
  MODO_COBRO,        // Módulo Pagos: cliente ingresa dinero
  MODO_ENTREGA       // Módulo Dispensación: entrega física (Sólidos y Líquidos)
};

// Resultado que el módulo de Selección entrega al director (main.cpp)
enum ResultadoSeleccion {
  SELECCION_EN_CURSO,            // El usuario aún está navegando o eligiendo
  SELECCION_LISTO_IR_A_PAGOS,    // Confirmó su pedido y desea pagar
  SELECCION_CANCELADA            // El usuario canceló la selección
};

// Resultado que el módulo de Pagos entrega al director (main.cpp)
enum ResultadoPago {
  PAGO_EN_CURSO,     // Esperando que el usuario inserte dinero / acerque tarjeta
  PAGO_EXITOSO,      // Dinero cubierto por completo, listo para entregar
  PAGO_CANCELADO     // Cancelado o tiempo agotado, devolver saldo y reiniciar
};
```

#### Fragmento exacto — Cancelación global y `switch` FSM (`src/main.cpp:154-234`)
```cpp
  // 2. BOTÓN DE CANCELACIÓN / DEVOLUCIÓN GLOBAL (Pin 5)
  if (boton == BOTON_CANCELAR) {
    if (modoActual != MODO_BIENVENIDA) {
      iluminarProductoSeleccionado(-1);
      sonarError();
      Serial.println(F("[CANCEL] Operacion cancelada por el usuario"));

      if (modoActual == MODO_COBRO && obtenerSaldoIngresado() > 0) {
        uint32_t saldo = obtenerSaldoIngresado();
        char lineaSaldo[21];
        snprintf_P(lineaSaldo, sizeof(lineaSaldo), PSTR("Devolviendo $%lu"), (unsigned long)saldo);
        limpiarPantalla();
        escribirLinea(0, F(" OPERACION CANCEL.  "));
        escribirLinea(1, lineaSaldo);
        escribirLinea(2, F(" Retire sus monedas "));
        escribirLinea(3, F(" Vuelva a intentar  "));
        mostrarDevolucionMonedas(saldo);
        delay(1800);
        reiniciarSaldoPago();
      } else {
        mostrarMensajeTemporal(F(" OPERACION CANCEL.  "), F(" Pedido cancelado   "), 1500,
                               F(" Sin saldo ingresado"), F(" Vuelva a intentar  "));
      }

      vaciarCarrito();
      modoActual = MODO_BIENVENIDA;
      pantallaBienvenidaLista = false;
      return;
    }
  }

  // 3. DIRECTOR DE ESTADOS (FSM)
  switch (modoActual) {
    // --- ESTADO 1: BIENVENIDA ---
    case MODO_BIENVENIDA:
      if (!pantallaBienvenidaLista) {
        mostrarLineas(F("********************"),
                      F("    DUALVEND 2.0    "),
                      F("  Snacks & Bebidas  "),
                      F(" [B1/B2] Iniciar    "));
        pantallaBienvenidaLista = true;
      }
      if (boton == BOTON_SIG_500 || boton == BOTON_OK_1000 || tecla != '\0') {
        sonarAceptado();
        vaciarCarrito();
        iniciarSeleccion();
        modoActual = MODO_SELECCION;
        pantallaBienvenidaLista = false;
      }
      break;

    // --- ESTADO 2: SELECCIÓN DE PRODUCTOS ---
    case MODO_SELECCION:
      if (procesarSeleccion(boton, tecla) == SELECCION_LISTO_IR_A_PAGOS) {
        iniciarPago(calcularTotalCarrito());
        modoActual = MODO_COBRO;
      }
      break;

    // --- ESTADO 3: COBRO Y RECEPCIÓN DE DINERO ---
    case MODO_COBRO: {
      ResultadoPago res = procesarPago(boton, tecla);
      if (res == PAGO_EXITOSO) {
        modoActual = MODO_ENTREGA;
      } else if (res == PAGO_CANCELADO) {
        iluminarProductoSeleccionado(-1);
        vaciarCarrito();
        reiniciarSaldoPago();
        modoActual = MODO_BIENVENIDA;
        pantallaBienvenidaLista = false;
      }
      break;
    }

    // --- ESTADO 4: ENTREGA FÍSICA Y DESCUENTO DE STOCK ---
    case MODO_ENTREGA:
      ejecutarEntregaProductos();
      modoActual = MODO_BIENVENIDA;
      pantallaBienvenidaLista = false;
      break;
  }
```

---

### 2.2 Operaciones Matriciales y Vectoriales — RA 1.3

> **Nota de honestidad técnica para el equipo:** En el firmware actual **no hay multiplicación de matrices ni inversión/álgebra lineal pesada** (en un ATmega328P con 2 KB de SRAM no era necesario forzarlo). Lo que **sí existe** en el código son arreglos bidimensionales, barrido matricial por hardware y operaciones vectoriales:

#### 1) Matriz 2D `4×4` y barrido fila–columna (`src/interfaz/entrada.cpp:6-15, 83-104`)
El teclado matricial se modela como una matriz $T \in \mathbb{C}^{4\times 4}$ y se escanea activando un vector fila a la vez (`P0..P3` en `0`) y leyendo el vector columna (`P4..P7`) por I2C:

```cpp
const uint8_t DIR_TECLADO_I2C = 0x20;
const uint8_t FILAS_TECLADO = 4;
const uint8_t COLS_TECLADO  = 4;

static const char teclas[FILAS_TECLADO][COLS_TECLADO] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
```
```cpp
static char escanearTeclaI2C() {
  char detectada = '\0';

  for (uint8_t r = 0; r < FILAS_TECLADO && detectada == '\0'; r++) {
    uint8_t mascara = 0xFF;
    bitClear(mascara, r);
    escribirPCF8574(mascara);

    if (Wire.requestFrom(DIR_TECLADO_I2C, (uint8_t)1) == 1 && Wire.available()) {
      uint8_t lectura = (uint8_t)Wire.read();
      for (uint8_t c = 0; c < COLS_TECLADO; c++) {
        if (bitRead(lectura, 4 + c) == 0) {
          detectada = teclas[r][c];
          break;
        }
      }
    }
  }

  escribirPCF8574(0xFF);
  return detectada;
}
```

#### 2) Producto punto vectorial para el total del carrito (`src/inventario.cpp:8-23, 69-75`)
El catálogo es un arreglo de estructuras (`TOTAL_PRODUCTOS = 9`) donde cada producto $i$ tiene cantidad `enCarrito` ($q_i$) y `precio` ($p_i$). El cálculo del total equivale al producto escalar $\vec{q} \cdot \vec{p} = \sum_{i=0}^{8} q_i \, p_i$:

```cpp
uint32_t calcularTotalCarrito() {
  uint32_t total = 0;
  for (uint8_t i = 0; i < TOTAL_PRODUCTOS; i++) {
    total += (uint32_t)catalogo[i].enCarrito * catalogo[i].precio;
  }
  return total;
}
```

#### 3) Vector de mapeo de bits para `74HC595` (`src/interfaz/indicadores.cpp:20-24, 45-54`)
Mapea el índice lineal del catálogo (`0..8`) a su posición física en la palabra de 16 bits de los dos registros de desplazamiento en cascada:

```cpp
static const uint8_t TOTAL_LEDS_PRODUCTO = 9;
static const uint8_t BIT_LED_PRODUCTO[TOTAL_LEDS_PRODUCTO] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
```

---

### 2.3 Cálculos Integro-Diferenciales sobre Señales Adquiridas — RA 1.4

#### 1) Integración numérica discreta del caudal (`src/liquidos.cpp:83-91, 136-166`)
**Sí está implementada.** El caudalímetro genera un tren de pulsos cuya frecuencia $f(t)$ es proporcional al caudal volumétrico $Q(t) = f(t) / K$, donde $K = 5.88\text{ pulsos/ml}$. Contar los flancos ascendentes en la ISR `contarPulso()` y dividir por $K$ realiza la integración discreta del caudal respecto al tiempo:
$$V(t) = \int_0^t Q(\tau)\,d\tau = \frac{1}{K} \int_0^t f(\tau)\,d\tau \approx \frac{N(t)}{K}$$

```cpp
// Parámetros de calibración y seguridad (fuente de verdad: Dis_Liq_A_copy.ino)
static const float FACTOR_CALIBRACION           = 5.88f;  // Pulsos por mililitro
static const unsigned long TIEMPO_MAX_SIN_FLUJO = 5000UL; // 5 s sin flujo -> apagado seguro

static volatile unsigned long contadorPulsos = 0;

static void contarPulso() {
  contadorPulsos++;
}
```
```cpp
    // Lectura atómica del contador de pulsos
    noInterrupts();
    unsigned long pulsosActuales = contadorPulsos;
    interrupts();

    float volumenActual_ml = (float)pulsosActuales / FACTOR_CALIBRACION;
```

#### 2) Derivada / tasa de cambio: qué SÍ hay y qué NO hay
> **Aclaración honesta:** El código **NO calcula explícitamente** la derivada numérica $Q(t) = \frac{dV}{dt} \approx \frac{\Delta V}{\Delta t}$ para mostrar caudal instantáneo en L/min.

Sin embargo, el algoritmo de seguridad en `src/liquidos.cpp:143-154` **sí evalúa la existencia de tasa de cambio positiva** ($\Delta N > 0$): cuando la variación de pulsos respecto al tiempo es nula ($\Delta N = 0$ durante $\Delta t \ge 5000\text{ ms}$), asume caudal cero y detiene la bomba:

```cpp
    // Verificar si sigue entrando flujo
    if (pulsosActuales > pulsosAnteriores) {
      pulsosAnteriores = pulsosActuales;
      ultimoTiempoFlujo = millis();
    }

    // Seguridad: apagar si pasan 5 s sin pulsos (tanque vacío o manguera tapada)
    if (millis() - ultimoTiempoFlujo >= TIEMPO_MAX_SIN_FLUJO) {
      detenerDosificacion();
      Serial.println(F("[LIQUIDOS][ALERTA] Bomba detenida por seguridad: No se detecta flujo."));
      return false;
    }
```

> **Advertencia para el equipo:** En `src/solidos.cpp:96` está la conversión del HC-SR04:
> `float distancia = (duracion * 0.0343f) / 2.0f;`
> Eso es **cinemática lineal ($d = v \cdot t / 2$)**, **NO** es una derivada ni una integral. No la presenten como cálculo integro-diferencial frente al profesor.

---

### 2.4 Referencia rápida de algoritmos clave de Sólidos y Líquidos

- **Arranque PWM escalonado y reintento HC-SR04 (`src/solidos.cpp:63-68, 114-160`):**
  - `VELOCIDAD_ARRANQUE = 150` (`200 ms`), `VELOCIDAD_MOTOR = 135`, `TIEMPO_MOTOR = 1500 ms`, `DISTANCIA_MAXIMA = 10 cm`, `TIEMPO_MAX_REINTENTO = 8000 ms`, pausa entre lecturas `60 ms`.
- **Liberación de `Timer2` en modo prueba motores (`src/solidos.cpp:193-196`):**
  - Pin `11` (`MOTOR_1`) y Pin `3` (`tone()` del buzzer) comparten `Timer2` en ATmega328P; al entrar a `*99#` se llama `iniciarSonido()` (`noTone(PIN_BUZZER)`) para garantizar PWM limpio en el Pin `11`.
- **Devolución de monedas (`src/interfaz/indicadores.cpp:93-113`):**
  - `monedas1000 = montoADevolver / 1000UL`, `monedas500 = (montoADevolver % 1000UL) / 500UL`.
