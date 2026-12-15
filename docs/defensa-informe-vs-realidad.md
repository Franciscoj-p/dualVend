# Plantilla de Defensa: Informe vs. Realidad y Preguntas Críticas — DualVend

Guía de bolsillo para los **10 minutos de preguntas** tras la exposición. Su objetivo es responder con **honestidad técnica y criterio ingenieril** cualquier contraste entre lo planteado en `docs/Informe Proyecto Taller de Ing 2.pdf` (Entrega 1) y lo realmente montado en el prototipo y en `src/`.

---

## 1. Matriz Punto por Punto: Informe (Entrega 1) vs. Prototipo Real (Entrega 2)

| # | Qué decía el Informe (Entrega 1) | Qué se montó realmente | Justificación técnica | Respuesta lista (20–30 s) |
| :-: | :--- | :--- | :--- | :--- |
| **1** | Chasis cerrado metálico con pintura anticorrosiva, acrílico retroiluminado, cerradura, barrera térmica, canal estanco de drenaje y escotilla unidireccional. | **Caja en cartón reciclado** respetando la distribución de zonas (interfaz al frente, sólidos arriba/caída, líquidos separados). | En la fase de prototipado académico se priorizó validar la integración electromecánica, hidráulica y de control antes de invertir en metalmecánica definitiva. | *"El diseño del informe responde a la versión comercial del producto. Para el prototipo funcional de esta entrega construimos el chasis en cartón reciclado manteniendo la separación física entre líquidos, sólidos y electrónica, lo que nos permitió iterar rápido sobre el cableado y validar toda la lógica."* |
| **2** | **2 tarjetas Arduino UNO R3.** | **1 solo Arduino UNO R3** (ATmega328P). | El uso de **bus I2C compartido** (`A4/A5` para LCD + teclado) y **2× `74HC595` en cascada** (`A0–A2`) liberó pines digitales suficientes para manejar todo sin comunicación inter-MCU. | *"Inicialmente proyectamos 2 Arduinos por cantidad de pines, pero al migrar el teclado a I2C con PCF8574 y los 9 LEDs a dos registros 74HC595 en cascada logramos controlar todo desde un único Arduino Uno, eliminando latencias y fallos de sincronización entre placas."* |
| **3** | **Lector RFID PN532 + Tarjeta Mifare 1k** (pago sin contacto). | **No implementado.** | En el mismo informe figuraba explícitamente como *"mejora propuesta"*, no como requisito mínimo de la especificación del curso. | *"El pago NFC se planteó como mejora opcional en la Entrega 1. Durante la integración decidimos priorizar la estabilidad de los tres módulos obligatorios y el cumplimiento de la simulación con pulsadores y teclado."* |
| **4** | **Monedero electrónico** físico. | **No implementado** (se usan pulsadores `B1`/`B2` y teclas `1`/`2`). | La especificación oficial del proyecto exige simular `$500` y `$1000` mediante pulsadores y la devolución mediante LEDs y parlante. | *"No incluimos monedero físico porque la especificación del proyecto establece simular el ingreso de $500 y $1000 con pulsadores y el cambio con LEDs y buzzer, que es exactamente lo que tenemos funcionando."* |
| **5** | **Electroválvula síncrona con bomba peristáltica + agua caliente.** | **1 bomba peristáltica + 1 relé (Pin 7) + caudalímetro (`INT0`) + agua ambiente a `30 ml`.** | Manejar agua caliente presurizada sobre una maqueta de cartón implicaba riesgo eléctrico/térmico y fugas; la bomba peristáltica dosifica y retiene el flujo al apagarse. | *"Por seguridad de la maqueta en cartón y simplicidad hidráulica usamos una bomba peristáltica controlada por relé con agua a temperatura ambiente, dosificando `30 ml` por ciclo. Al ser peristáltica, los rodillos sellan la manguera al detenerse y el volumen es configurable en una sola constante."* |
| **6** | **2 microswitches** para contar vueltas de espiral en sólidos. | **Sensor ultrasónico HC-SR04** (Pines `12 TRIG`, `10 ECHO`) + PWM con arranque escalonado + reintento `8 s`. | Un microswitch solo detecta que el resorte giró, no que el paquete cayó; el HC-SR04 verifica la entrega física real en la bandeja. | *"Sustituimos los microswitches por un HC-SR04 en la zona de caída. Eso nos dio una mejora real: el sistema no asume que el producto salió porque el motor giró, sino que verifica la presencia del paquete a `<= 10 cm` y reintenta hasta 8 s si no ha caído."* |
| **7** | **6 sólidos** en catálogo (`01`–`06`) + **2 LEDs** de cambio en materiales. | **6 sólidos completos** (`01, 02` con motor; `03`–`06` simulados por LED) + **3 líquidos** (`07`–`09`) + **11 LEDs activos** vía `2×74HC595`. | Se cumple el mínimo exacto de la especificación (6 sólidos, 2 motores reales + 4 LEDs, y 3 líquidos) optimizando pines con registros de desplazamiento. | *"Cumplimos el requisito mínimo completo: 2 motores reales (`01`–`02`) más 4 productos sólidos simulados con LEDs (`03`–`06`), y las 3 bebidas (`07`–`09`). Además mejoramos el sistema usando dos registros 74HC595 en cascada para manejar los 9 LEDs de producto y los 2 de cambio."* |
| **8** | **Cronograma ideal** (M1 sem 8, M2 sem 9, M3 sem 10, integración sem 11). | Integración iterativa con ajustes finales de hardware/calibración. | En la práctica surgieron ajustes (arranque PWM de motores, conflicto `Timer2` pin 11 vs buzzer pin 3, calibración `5.88 pulsos/ml`). | *"Respetamos la división por subgrupos y contratos de funciones desde el inicio, y usamos entornos separados en PlatformIO (`solo_interfaz`, `prueba_solidos`, `prueba_liquidos`) para probar cada módulo antes de la integración final."* |

---

## 2. Respuestas a Preguntas Difíciles sobre Resultados de Aprendizaje (RA)

### P1 (RA 1.3): *"¿Dónde están las operaciones matriciales en su código?"*
- **Qué NO decir:** No decir que calcularon inversas, determinantes ni multiplicación de matrices si no están en `src/`.
- **Respuesta honesta y sólida:**
  > *"En un ATmega328P con 2 KB de SRAM no implementamos álgebra matricial pesada, pero sí aplicamos estructuras matriciales y vectoriales en tres puntos concretos: primero, la matriz `4×4` del teclado en `entrada.cpp` (`teclas[4][4]`) escaneada por barrido de vector fila y lectura de vector columna vía PCF8574; segundo, el cálculo del total del carrito en `inventario.cpp` como un producto punto entre el vector de cantidades y el vector de precios ($\sum q_i \cdot p_i$); y tercero, tablas vectoriales de direccionamiento en `indicadores.cpp` y `PROGMEM` en `sonido.cpp`."*

### P2 (RA 1.4): *"El caudalímetro mide volumen (integral), pero ¿dónde está la derivada?"*
- **Qué NO decir:** No decir que `(duracion * 0.0343f) / 2.0f` del HC-SR04 es una derivada (es cinemática lineal).
- **Respuesta honesta y sólida:**
  > *"La integración discreta sí la ejecutamos explícitamente en `liquidos.cpp`: la interrupción `INT0` acumula pulsos del caudalímetro proporcionales al caudal $Q(t)$, y al dividir `contadorPulsos / 5.88` obtenemos la integral discreta $V(t) \approx N(t)/K$ hasta alcanzar `30 ml`. No mostramos una derivada numérica $dV/dt$ en pantalla, pero sí monitoreamos si la tasa de cambio $\Delta N/\Delta t$ cae a cero: si durante `5 segundos` no hay variación de pulsos (`pulsosActuales > pulsosAnteriores` es falso), el sistema asume flujo nulo y corta el relé por seguridad. Si quisiéramos reportar caudal instantáneo en ml/s, bastaría dividir `(pulsosActuales - pulsosAnteriores) / 5.88` entre `0.25 s` en el bloque de reporte cada `250 ms`."*

### P3: *"¿Por qué dosifican solo 30 ml y no un vaso completo?"*
- **Respuesta:**
  > *"Por agilidad durante la demostración y control del agua dentro de la maqueta de cartón. En `liquidos.cpp` es una constante (`CANTIDAD_OBJETIVO_ML = 30.0f`), así que cambiarlo a `150 ml` o `200 ml` es modificar un solo número sin tocar la lógica de interrupciones ni seguridad."*

### P4: *"¿Qué pasa si un producto sólido se atasca, si se acaba el agua, o si el usuario se arrepiente en medio del pago?"*
- **Respuesta:**
  > *"Cada falla tiene corte seguro:*
  > 1. *Si se arrepiente en cobro, `B3` cancela globalmente y devuelve exactamente el saldo ingresado en LEDs y tonos de `$1000` y `$500`.*
  > 2. *Si un sólido no cae tras el giro inicial, reintenta hasta `8 segundos` y luego detiene el motor.*
  > 3. *Si en líquidos no llegan pulsos durante `5 segundos`, apaga el relé para no quemar la bomba en seco.*
  > 4. *En cualquiera de los dos fallos (sólido o líquido, incluyendo parada de emergencia `B3`), `ejecutarEntregaProductos()` en `src/main.cpp` **reembolsa automáticamente el valor del producto no entregado** vía `mostrarDevolucionMonedas(p->precio)` y conserva intacto su stock."*

### P5: *"¿Por qué tuvieron que reiniciar el sonido en el modo `*99#`?"*
- **Respuesta:**
  > *"Porque en el Arduino Uno el Pin `3` (`tone()` del buzzer) y el Pin `11` (`MOTOR_1`) comparten el `Timer2` interno del ATmega328P. Al ejecutar `noTone()` dentro de `iniciarSonido()` liberamos el timer para que el PWM del Motor 1 funcione sin interferencias."*

---

## 3. Reglas de Oro para los 10 Minutos de Preguntas

1. **Nunca inventen hardware ni código que no existe.** Si algo no entró (NFC, monedero, agua caliente, electroválvula aparte), díganlo directo y expliquen *por qué* (alcance, seguridad, prioridad de integración).
2. **Cada subgrupo defiende su módulo:**
   - Preguntas de FSM / I2C / 74HC595 / pagos / matrices → responde **Subgrupo 01**.
   - Preguntas de motores / PWM / HC-SR04 → responde **Subgrupo 02**.
   - Preguntas de bomba / relé / caudalímetro / integral → responde **Subgrupo 03**.
3. **Respalden con el código:** si dudan de un dato, citen el archivo (`main.cpp`, `liquidos.cpp`, `solidos.cpp`, `inventario.cpp`) o muestren el comportamiento con `*99#` / `*88#`.
