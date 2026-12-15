# Guía de Diapositivas (10 Slides Esenciales) — Sustentación Final DualVend

**Asignatura:** Taller de Ingeniería II — Universidad del Valle (EIEE)  
**Docente:** Asfur Barandica L.  
**Fecha de entrega:** 15 de diciembre de 2026 (Entrega 2 — 25 % de la nota)  
**Duración máxima:** **25 minutos de exposición** (corte estricto) + **10 minutos de preguntas**  
**Grupo 2 — Integrantes:**
- **Subgrupo 01 (Interfaz, Pagos y FSM):** Juan Francisco Popo, Juan Eduardo Sanipatin
- **Subgrupo 02 (Sólidos / Empaquetados):** Andres Felipe Ramirez, Samuel Felipe Garces
- **Subgrupo 03 (Líquidos):** Andres Felipe Ceron, Cristian Andres Cuellar

---

## 1. Presupuesto de Tiempos (10 Slides = 25 Minutos Exactos)

| Slide | Tema | Tiempo | Acumulado | Responsable | RA |
| :---: | :--- | :---: | :---: | :--- | :--- |
| **1** | Portada e Identidad DualVend | 1 min | 01:00 | Integrante 1 | 3.1, 6.1 |
| **2** | Problema y Diseño Exterior (Concepción vs. Prototipo) | 2 min | 03:00 | Integrante 1 | **3.1** |
| **3** | Trabajo en Equipo, Arquitectura y 1 Arduino Uno | 2 min | 05:00 | Subgrupo 01 | **6.1** |
| **4** | Módulo 01: Interfaz, Catálogo (9 productos) y Pagos | 4 min | 09:00 | Subgrupo 01 | **1.2** |
| **5** | Lógica Central: Máquina de Estados Finitos (FSM) | 3 min | 12:00 | Subgrupo 01 | **1.2** |
| **6** | Módulo 02: Sólidos (2 Motores PWM + HC-SR04 + 4 LEDs) | 3 min | 15:00 | Subgrupo 02 | **1.2** |
| **7** | Módulo 03: Líquidos (Bomba, Relé, Caudalímetro `INT0`) | 3 min | 18:00 | Subgrupo 03 | **1.4** |
| **8** | Evidencia Matemática: Matrices (1.3) e Integral (1.4) | 3 min | 21:00 | Subgrupos 01 y 03 | **1.3, 1.4** |
| **9** | Demostración en Vivo (Compra Mixta + Cambio) | 3 min | 24:00 | Todo el equipo | **Todos** |
| **10** | Brechas vs. Informe y Conclusiones | 1 min | **25:00** | Cierre | **3.1, 6.1** |

> **Regla de oro:** Si llegan al minuto **21:00** sin iniciar la Demo, pasen directo a la **Slide 9** para asegurar **3 minutos limpios de demostración en vivo**.

---

## 2. Contenido Detallado de las 10 Diapositivas

### Slide 1 — Portada e Identidad DualVend
- **Tiempo:** 1 min | **Expositor:** Integrante 1 | **RA:** 3.1, 6.1
- **Texto en slide:**
  - **DualVend** — *Snacks y Bebidas en un Solo Sistema*
  - *"Dual"* (arquitectura híbrida sólidos + líquidos) + *"Vend"* (vending machine).
  - Taller de Ingeniería II — Entrega Final (15/12/2026) — Grupo 2 (6 integrantes).
- **Visual sugerido:** Logotipo de DualVend + foto frontal del prototipo físico armado.

---

### Slide 2 — Problema y Diseño Exterior (Concepción vs. Prototipo)
- **Tiempo:** 2 min | **Expositor:** Integrante 1 | **RA:** 3.1
- **Texto en slide:**
  - **Problema:** Las expendedoras convencionales separan snacks empacados de bebidas; DualVend integra ambos en una compra mixta.
  - **Criterios de diseño exterior:**
    - Ergonomía: LCD 20×4, teclado 4×4 y 3 pulsadores agrupados al frente.
    - Seguridad y separación física: zona húmeda (bomba/mangueras) aislada de la electrónica y de los snacks.
    - Visibilidad: 11 LEDs indicadores (`9` productos + `2` devolución).
  - **Prototipo construido:** Caja en **cartón reciclado** que valida distribución espacial, ergonomía y operación real de los 3 módulos.
- **Visual sugerido:** Comparativa lado a lado: boceto de diseño exterior (Informe 1) vs. foto real del prototipo en cartón señalando cada zona.

---

### Slide 3 — Trabajo en Equipo, Arquitectura y Optimización de Hardware
- **Tiempo:** 2 min | **Expositor:** Subgrupo 01 | **RA:** 6.1
- **Texto en slide:**
  - **3 Subgrupos con contratos claros (`module-contracts.md`) y PlatformIO (4 entornos):**
    - **Subgrupo 01:** Interfaz, Pagos y FSM (`main.cpp`, `interfaz/`, `inventario.cpp`, `seleccion.cpp`, `pagos.cpp`).
    - **Subgrupo 02:** Sólidos (`solidos.cpp` — pines `9, 10, 11, 12`).
    - **Subgrupo 03:** Líquidos (`liquidos.cpp` — pines `2, 7`).
  - **1 solo Arduino Uno R3 (ATmega328P):**
    - Bus **I2C (`A4/A5`)**: LCD 20×4 (`0x27`) + Teclado 4×4 PCF8574 (`0x20`).
    - **2× `SN74HC595N` en cascada (`A0–A2`)**: 11 LEDs con solo 3 pines.

```mermaid
flowchart TD
    IN["Entradas: 3 Pulsadores (5,6,8) + Teclado 4x4 I2C (0x20)"] --> MAIN["Director FSM: main.cpp (Arduino Uno R3)"]
    MAIN --> INV["Inventario y Carrito (9 productos)"]
    MAIN --> SEL["Módulo Selección"]
    MAIN --> PAG["Módulo Pagos (+500 / +1000 / Cambio)"]
    MAIN --> SOL["Módulo Sólidos: M1(11), M2(9) + HC-SR04(12,10)"]
    MAIN --> LIQ["Módulo Líquidos: Relé Bomba(7) + Flujo INT0(2)"]
    MAIN --> OUT["Salidas: LCD 20x4 I2C (0x27) + 2x74HC595 (11 LEDs) + Buzzer(3)"]
```

---

### Slide 4 — Módulo 01: Interfaz, Catálogo (9 Productos) y Pagos
- **Tiempo:** 4 min | **Expositor:** Subgrupo 01 | **RA:** 1.2
- **Texto en slide:**
  - **Entradas (antirrebote `35 ms`):** `B1` (Pin 6: Sig/`+$500`), `B2` (Pin 8: OK/`+$1000`), `B3` (Pin 5: Cancelar/Emergencia) + Teclado 4×4 (`01–09`, `A/B`, `C/*`, `#`).
  - **Catálogo mínimo cumplido (9 productos):**
    - **6 Sólidos:** `01` Galletas (`$1000`, Motor 1), `02` Choclito (`$1500`, Motor 2), `03` Chocolate (`$2000`, LED), `04` Mani (`$1500`, LED), `05` Torta (`$2500`, LED), `06` Gomitas (`$1000`, LED).
    - **3 Líquidos:** `07` Agua (`$1500`), `08` ChocoCal (`$2000`), `09` Aromatica (`$1000`).
  - **Pagos y cambio:** Suma `+$500` / `+$1000` hasta cubrir total y confirmar con `#`; devuelve cambio con LEDs y tonos diferenciados (`$1000` Rojo `1760 Hz`, `$500` Naranja `987 Hz`).
- **Visual sugerido:** Foto de la LCD 20×4 en selección/cobro + foto de los LEDs en protoboard.

---

### Slide 5 — Lógica Central: Máquina de Estados Finitos (FSM)
- **Tiempo:** 3 min | **Expositor:** Subgrupo 01 | **RA:** 1.2
- **Texto en slide:**
  - **FSM Principal (`src/main.cpp`):** 4 estados (`MODO_BIENVENIDA`, `MODO_SELECCION`, `MODO_COBRO`, `MODO_ENTREGA`) + sub-FSM en `seleccion.cpp` (`SUBMODO_CATALOGO` ↔ `SUBMODO_PREGUNTA_CARRITO`).
  - **Seguridad:** Cancelación global asíncrona con `B3` (devuelve saldo si estaba en cobro), **reembolso automático** si falla la entrega de cualquier producto (sin descontar stock) y modos de diagnóstico `*99#` (motores), `*88#` (líquidos) y `*77#`.

```mermaid
stateDiagram-v2
    [*] --> MODO_BIENVENIDA
    MODO_BIENVENIDA --> MODO_SELECCION : "B1 / B2 / Tecla"
    MODO_SELECCION --> MODO_COBRO : "Confirmar carrito (# o B2)"
    MODO_COBRO --> MODO_ENTREGA : "Saldo >= Total y tecla #"
    MODO_ENTREGA --> MODO_BIENVENIDA : "Fin entrega + descuenta stock"
    MODO_SELECCION --> MODO_BIENVENIDA : "B3 (Cancelar)"
    MODO_COBRO --> MODO_BIENVENIDA : "B3 (Devolver saldo)"
```

---

### Slide 6 — Módulo 02: Dispensado de Sólidos
- **Tiempo:** 3 min | **Expositor:** Subgrupo 02 | **RA:** 1.2
- **Texto en slide:**
  - **2 Actuadores reales (`01` Pin 11, `02` Pin 9) + 4 simulados por LED (`03`–`06` vía `74HC595` `SR1 Q2–Q5`).**
  - **Arranque PWM escalonado:** Pulso inicial `150` (`200 ms`) para vencer inercia + régimen `135` hasta completar `1500 ms`.
  - **Verificación real con HC-SR04 (Pines `12 TRIG`, `10 ECHO`):**
    - Mide caída física (`distancia <= 10 cm`) en lugar de solo contar vueltas.
    - Si no cae: reintento automático cada `60 ms` con corte de seguridad a `8000 ms`, parada `B3` y **reembolso automático** si falla la entrega.
  - **Modo prueba `*99#`:** Libera `Timer2` (`noTone`) para evitar conflicto con PWM del Pin 11.
- **Visual sugerido:** Foto de los motores/espirales + HC-SR04 apuntando a la zona de caída.

---

### Slide 7 — Módulo 03: Dispensado de Líquidos
- **Tiempo:** 3 min | **Expositor:** Subgrupo 03 | **RA:** 1.4
- **Texto en slide:**
  - **Hardware real (`07` Agua, `08` ChocoCal, `09` Aromatica):**
    - **1 Bomba peristáltica** + **1 Relé** en Pin `7` (activo en `LOW`).
    - **1 Caudalímetro** en Pin `2` (`INT0`, flanco `RISING`).
    - Agua a temperatura ambiente, dosis de `30 ml` (~177 pulsos a `5.88 pulsos/ml`).
  - **Protecciones:**
    - Lectura atómica de `contadorPulsos` y reporte en LCD cada `250 ms`.
    - **Corte por falta de flujo (`5000 ms`)** si tanque vacío o manguera tapada + parada `B3` y **reembolso automático** si falla la entrega.
  - **Modo prueba `*88#`:** Bomba manual (`B1`), test automático `30 ml` (`B2`) y pulsos en vivo.
- **Visual sugerido:** Foto de bomba peristáltica, relé, caudalímetro y mangueras en el prototipo.

---

### Slide 8 — Evidencia Matemática: Matrices (RA 1.3) e Integral (RA 1.4)
- **Tiempo:** 3 min | **Expositor:** Subgrupos 01 y 03 | **RA:** 1.3, 1.4
- **Texto en slide:**
  - **RA 1.3 — Estructuras Matriciales y Vectoriales:**
    - **Matriz `4×4` I2C (`entrada.cpp`):** Barrido por vector fila (`P0..P3`) y lectura por vector columna (`P4..P7`) en `teclas[4][4]`.
    - **Producto punto del carrito (`inventario.cpp`):** $T = \sum_{i=0}^{8} q_i \cdot p_i = \vec{q} \cdot \vec{p}$.
    - **Vectores en memoria:** Mapeo `BIT_LED_PRODUCTO[9]` (`indicadores.cpp`) y tablas `PROGMEM` (`sonido.cpp`).
  - **RA 1.4 — Integración Discreta del Caudal (`liquidos.cpp`):**
    - Frecuencia de pulsos proporcional al caudal $Q(t) = f(t)/K$ ($K = 5.88\text{ pulsos/ml}$).
    - Suma discreta en ISR `INT0`: $V(t) = \int_0^t Q(\tau)\,d\tau \approx \frac{N(t)}{K}$.
    - Evaluación de tasa nula ($\Delta N = 0$ por `5 s`) para apagado seguro.
- **Visual sugerido:** Matriz `4×4` + curva `Q(t)` integrada hasta `30 ml`.

---

### Slide 9 — Demostración en Vivo
- **Tiempo:** 3 min | **Expositor:** Todo el equipo (1 opera, 1 narra) | **RA:** Todos
- **Guion de la demo:**
  1. **Compra mixta:** Seleccionar `01` (Galletas, `$1000`) + `07` (Agua, `$1500`) → Total `$2500`.
  2. **Pago con cambio:** Ingresar `$3000` (`B2` × 3) → Confirmar `#` → Devolución de `$500` (LED naranja + tono 987 Hz).
  3. **Entrega real:** Motor 1 + detección HC-SR04 → Bomba peristáltica dosifica `30 ml` y corta automáticamente.
  4. *(Opcional 20 s)*: Mostrar un sólido simulado (`05`/`06`) o cancelación con `B3`.

---

### Slide 10 — Brechas frente al Informe Inicial y Conclusiones
- **Tiempo:** 1 min | **Expositor:** Integrante cierre | **RA:** 3.1, 6.1
- **Texto en slide:**
  - **Evolución del alcance:**
    - **1 Arduino Uno** en lugar de 2 (ahorro de pines vía I2C + `2× 74HC595`).
    - **HC-SR04** en lugar de microswitches (verifica caída real del paquete).
    - **Prototipo en cartón reciclado**, agua ambiente (`30 ml`) con bomba peristáltica, y simulación de `$500`/`$1000` por pulsadores (sin NFC/monedero).
  - **Conclusión:** Sistema híbrido funcional, modular y seguro que cumple los requisitos mínimos (`6` sólidos + `3` líquidos, `2` actuadores reales, caudalímetro y devolución audiovisual).

---

## 3. Checklist Previo a la Demo

- [ ] Fuentes de **5 V** (lógica) y **12 V** (motores/bomba) con GND común firme.
- [ ] Snacks cargados en espirales `01` (Galletas) y `02` (Choclito) frente al HC-SR04.
- [ ] Reservorio con agua, vaso en la salida y manguera purgada con `*88#` → `B1`.
- [ ] Verificación rápida de motores con `*99#`.
- [ ] Monitor Serie abierto (`115200` baud) como respaldo.
