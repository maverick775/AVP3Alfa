# AVP3Alfa v0.3 — 8. Shield para Arduino Mega2560: requisitos G2 (prototipo de ingeniería)

- Fecha: 2026-11-30. Estado: **requisitos y propuesta de diseño para el prototipo de ingeniería (rev A)**. No es esquemático, no es pinout final, nada está validado en banco.
- Línea base **[PROP-LB]** (2026-11-30): Arduino Mega2560 "V2" como placa base de desarrollo; foto del vendedor HAISEN "CAT1 24x24" con A7670G LABE como referencia del módem; decisiones recomendadas de la evaluación del 2026-11-30 adoptadas como línea base (DB-1 P1, DB-3 binario, DB-4 (a), DB-5 LED en el shield, DB-7, DB-8, DB-9 U1). DB-2 y DB-6 siguen **abiertas**.
- Referencia de código: `maverick775/AVP-2SIM` `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643` (re-verificado el 2026-11-30).
- Etiquetas: **[PROP-LB]** línea base del propietario · **[VER]** verificado en código · **[IMG]** observado en la foto del vendedor, sin documento técnico · **[DIS]** propuesta · **[CALC]** calculado · **[PEND]** pendiente de dato o prueba.

---

## 8.0 Hallazgo que corrige documentos anteriores

**El transmisor a repetidores usa el pin 13, no el 15.** [VER]

- `examples/Programacion/AVP2_7/AVP2_7.ino:102` define `RC_TX 13`, y `repeater()` llama a `mySwitch.enableTransmit(RC_TX)` (línea 476).
- `RP_TRANSMIT 15` (línea 106) se pasa a `mySwitch.setRepeatTransmit(RP_TRANSMIT)` (línea 229): es el **número de repeticiones** de cada envío, no un pin.
- El pin 13 también es `LED_BUILTIN`, y `SIM800Manager` lo usa como "LED de módem muerto" (`src/SIM800Manager/SIM800Manager.cpp:51`). Hoy ambos usos comparten pin. Es un conflicto existente, que desaparece en AVP3Alfa al retirar `SIM800Manager`.
- `main` (2.7.3) tiene las mismas definiciones: lo instalado en campo transmite por el 13.

Consecuencias:
1. La Entrega 1 (IF-07, §2.5), el documento 1 (RF-08), el documento 3 §3.2 y la memoria del proyecto dicen "pin 15". Eso es incorrecto. **`Serial3` (pines 14/15) también está libre.**
2. Tiempo bloqueante de `repeater()` [CALC]: protocolo 1 de RCSwitch, pulso de 350 µs, 32 bits → (32 × 4 + 32) × 350 µs ≈ 56 ms por trama; 15 repeticiones ≈ 0.84 s por `send()`; 5 envíos + 5 × 250 ms ≈ **5.5 s** con la recepción RF y el lazo principal detenidos. Esto fija la cota inferior de `T_ack` del bridge (doc. 3 §3.8) mientras `repeater()` siga siendo bloqueante. El comentario del código ("RP_TRANSMIT=20") está desactualizado.

---

## 8.1 Objetivo y alcance de la rev A

**Objetivo:** una placa que se apila sobre una Mega2560 estándar y contiene todo lo nuevo de AVP3Alfa (Pico 2, adaptación de niveles, alimentación del módem, interfaz al módem, memoria de configuración del Pico e indicación local), sin cambiar lo que la MEGA ya maneja (RF, sirena, suministro).

Dentro de la rev A:
1. Zócalo para Raspberry Pi Pico 2 (módulo, no RP2350 suelto) con acceso a USB y SWD.
2. Bridge MEGA ↔ Pico con adaptación de niveles por dirección.
3. Interfaz al módulo HAISEN A7670G (alimentación conmutable, UART con nivel seleccionable, PWR-K, SLEEP).
4. Entrada de 12 V propia con protección, regulador de lógica y regulador del módem.
5. Memoria FRAM SPI para el Pico (ver documento 9, ADR-002).
6. LED de estado manejado por la MEGA (DB-5, estado D2) y LED de comunicaciones manejado por el Pico.
7. Puntos de prueba en todos los rieles y líneas de interfaz.
8. Huellas **sin poblar (DNP)**: reset cruzado MEGA ↔ Pico, microSD, RTC, cabecera LoRa, memoria externa para la MEGA (solo si DB-2 lo exige), entradas protegidas (solo si DB-6 lo exige), resistencias para fijar el estado de los pines 7/8 en reset.

Fuera de la rev A:
- Drivers de sirena y relevadores: siguen en el hardware instalado; el shield solo deja pasar los pines 7 y 8.
- Receptor RF, CC1101 y transmisor a repetidores: se conservan como están (pines 2, 13, 50–53).
- Audio del módem (DP-05: sin audio).
- Segunda SIM activa (DB-9 = U1).
- Cargador de batería: no se diseña hasta el censo (F3–F7).

## 8.2 Datos de partida y su estado

| Dato | Valor | Estado |
|---|---|---|
| Placa base de desarrollo | Arduino Mega2560 "V2" | [PROP-LB]. Revisión exacta (R2/R3) sin confirmar. Ver §8.8 |
| Equipos de campo | Desconocido | [PEND] censo (documento 7). El shield apilable solo aplica si el campo usa Mega estándar |
| Módem | A7670G LABE en portadora HAISEN "CAT1 24x24" | [IMG] |
| Entrada de alimentación de la portadora | Serigrafía "5-12V" | [IMG]. Regulador a bordo (encapsulado tipo TO-252) sin identificar: ¿buck o LDO? [PEND] E-01 |
| Señales expuestas por la portadora | `5-12V`, `GND`, `UTX`, `URX`, `PWR-K`, `GND`, `SLEEP`, `SPK±`, `MIC±`; aparte `VBUS/DM/DP/GND` (USB) y micro-USB | [IMG]. **No** expone RESET, RI, STATUS ni NETLIGHT en el header |
| Nivel lógico de `UTX`/`URX` | Desconocido (el módulo trabaja a 1.8 V según HD V1.00; la portadora puede adaptar a 3.3 V) | [PEND] E-01 y E-08 |
| Polaridad de `PWR-K` | Desconocida (el módulo usa PWRKEY activo en bajo; la portadora puede invertir) | [PEND] E-01 |
| Ranuras SIM | Dos ("SIM1", "SIM2"); el vendedor indica que la doble SIM depende de módulo y firmware y que por defecto es una | [IMG]. Coherente con U1 |
| Antenas | Tres IPEX: "4G/NB" (principal), "GPS(4G)", "GPS(NB)" | [IMG]. Solo se usa la principal |
| Fuente de campo | 12 V / 5 A nominal; batería de plomo-ácido de 12 V | [PROP]. Ah, sirena y cargador [PEND] |

Consecuencia de que la portadora no exponga RESET: la escalera de recuperación del contrato (doc. 2 §2.4) queda en **AT de reinicio → pulso PWR-K → corte de alimentación**. El corte de alimentación del shield pasa a ser el único recurso duro, así que el load switch es obligatorio. Sin RI, las llamadas y SMS entrantes se detectan por URC en la UART (`RING`, `+CLIP`, `+CMTI`/`+CMT`), lo que coincide con CALL-01 del documento 1.

## 8.3 Diagrama de bloques [DIS]

```
 12 V campo ──► J_PWR (bornera) ──► Fusible ──► Polaridad inversa (P-MOSFET) ──► TVS ──► 12V_PROT
                                                                                         │
                     ┌───────────────────────────────────────────────┬────────────────────┤
                     │                                               │                    │
               Buck 5V_LOG (≥1 A)                         Buck 5V_MDM (≥3 A)        Divisor ─► ADC Pico (12V_SENSE)
                     │                                               │
          ┌──────────┼───────────┐                         Load switch (EN = Pico, defecto OFF)
          │          │           │                                   │
      Schottky   LED/FRAM/   (opcional)                     Bulk ≥ 470 µF + cerámicos
          │      traductores  0 Ω a 12 V                             │
     Pico VSYS      lado 3V3   para portadora               J_MDM: 5-12V, GND, UTX, URX, PWR-K, SLEEP
          │                    si E-01 lo pide                       │
   ┌──────┴──────────┐                                     ┌─────────┴─────────┐
   │  Pico 2         │ UART0 ◄─► 74LVC1T45 ×2 (3V3↔VMDM) ◄─►│ HAISEN A7670G     │
   │  (zócalo)       │ GPIO  ──► NMOS open-drain ─────────► │ PWR-K             │
   │                 │ GPIO  ──► 74LVC1T45 ──────────────►  │ SLEEP             │
   │                 │ SPI0  ◄─► FRAM 64 KB                  └───────────────────┘
   │                 │ SPI1  ─ ─► J_LORA (DNP)    SPI0 CS2 ─ ─► microSD (DNP)
   │                 │ UART1 ◄─► 74LVC1T45 ×2 (3V3↔5V MEGA) ◄─► MEGA Serial2 (16 TX2 / 17 RX2)
   │                 │ GPIO  ──► LED_COM
   └─────────────────┘                                  MEGA D22 ──► LED_STATE (estado degradado, DB-5)
                                                        MEGA 2, 4, 7, 8, 13, 50–53: pasan sin cambio
   Arduino Mega2560 (debajo, alimentada por su propio VIN/jack como hoy)
```

Decisiones de este diagrama:
- **La MEGA no se alimenta desde el shield** ni el shield se alimenta del pin VIN de la MEGA. El pico de corriente del módem no debe pasar por el diodo y las pistas de la Mega. Masa común por los headers y además por un cable o borne de masa de sección adecuada.
- **El shield nunca inyecta 5 V en el pin 5V de la MEGA.** Evita la retroalimentación hacia el USB de la Mega y hacia su regulador.
- **Cada traductor toma su referencia del riel de cada lado** (5 V de la propia MEGA, 3V3 del Pico, el nivel de la portadora). Si un lado está apagado, el traductor deja su salida en alta impedancia (función Ioff del 74LVC1T45, a confirmar en la hoja de datos del fabricante elegido) en lugar de alimentarlo por las líneas.

## 8.4 Árbol de potencia y presupuesto (provisional)

| Riel | Origen | Cargas | Corriente típica | Pico | Estado |
|---|---|---|---|---|---|
| 12V_PROT | Fuente/batería de campo | Bucks del shield | ≈ 0.1 A [CALC] | ≈ 1.1 A sin sirena [CALC] | Depende de la eficiencia de los bucks |
| 5V_LOG | Buck ≥ 1 A | Pico 2 (VSYS), FRAM y traductores (vía 3V3 del Pico), LEDs | 30–60 mA [CALC, sin medir] | < 150 mA | El 3V3 del Pico entrega < 300 mA (DS Pico 2, Entrega 1 §6.2) |
| 5V_MDM | Buck ≥ 3 A | Portadora HAISEN | Reposo registrado: decenas de mA [PEND] | ≈ 2.5 A a 5 V si el módulo pide 2.8 A en VBAT con 85 % de eficiencia [CALC sobre HD V1.00, provisional] | Ver nota |
| MEGA | Su propio VIN (como hoy) | MEGA, receptor RF, CC1101 | [PEND] medir | — | Sin cambios |
| Sirena | Instalación existente | Sirena | [PEND] censo G1–G2 | — | Fuera del shield |

Nota sobre el módem: no se sabe si el regulador de la portadora es buck o lineal. Si fuera lineal, alimentarlo con 12 V disiparía (12 − 3.8) V × corriente media, inaceptable en gabinete cerrado; con 5 V la pérdida baja a (5 − 3.8) V × corriente media. Por eso la propuesta es un **buck dedicado de 5 V para el módem**, con un puente de 0 Ω (DNP) para alimentar la portadora directo de 12 V si E-01 demuestra que su regulador es conmutado. La decisión final sale de E-01 (identificar el regulador) y E-04 (medir la caída en ráfaga).

Protección de entrada [DIS]:
- Fusible (PTC o fusible de cartucho) dimensionado con E-03.
- Protección contra polaridad inversa con P-MOSFET (no diodo serie, para no perder 0.5–0.7 V con batería baja).
- TVS unidireccional con tensión de trabajo ≥ 16 V. Una batería de plomo-ácido en carga puede llegar a ~14.4–14.7 V; la tensión de trabajo no debe quedar por debajo de eso. Los bucks se eligen con entrada nominal ≥ 36 V para tener margen sobre la tensión de bloqueo del TVS.

## 8.5 Matriz de interfaces y niveles

| ID | Señal | De → a | Nivel | Componente [DIS] | Estado si un lado está apagado o en reset | Estado |
|---|---|---|---|---|---|---|
| IF-01a | BRIDGE_M2P | MEGA TX2 (16) → Pico RX (UART1) | 5 V → 3.3 V | 74LVC1T45, VCCA = 5 V MEGA, VCCB = 3V3 Pico | MEGA en reset: TX2 en alta impedancia → pull-up en el lado A para mantener reposo. Pico apagado: Ioff, sin corriente hacia el Pico | [DIS] |
| IF-01b | BRIDGE_P2M | Pico TX (UART1) → MEGA RX2 (17) | 3.3 V → 5 V | 74LVC1T45, VCCA = 3V3, VCCB = 5 V | Pico apagado o en reset: pull-up en el lado B para que la MEGA vea reposo, no un flujo de bytes falsos | [DIS]. Salida a 5 V completos, sin depender del VIH de 3.0 V del ATmega |
| IF-03a | MDM_TX | Pico TX (UART0) → `URX` portadora | 3.3 V → VMDM | 74LVC1T45, VCCB = VMDM | Módem apagado (load switch abierto): Ioff, no se alimenta el módem por la línea | [PEND] VMDM |
| IF-03b | MDM_RX | `UTX` portadora → Pico RX (UART0) | VMDM → 3.3 V | 74LVC1T45 | Módem apagado: pull-up en el lado Pico | [PEND] VMDM |
| IF-04a | MDM_PWRK | Pico GPIO → `PWR-K` | Open-drain | NMOS pequeño, pull-down en la compuerta | Pico en reset: compuerta en bajo, PWR-K sin pulsar | [PEND] polaridad |
| IF-04b | MDM_SLEEP | Pico GPIO → `SLEEP` | 3.3 V → VMDM | 74LVC1T45 o resistencia + puente | Definir nivel que mantiene al módem despierto | [PEND] función exacta de `SLEEP` en la portadora |
| IF-05 | MDM_PWR_EN | Pico GPIO → load switch | 3.3 V | Pull-down externo | Pico en reset o sin programar: **módem apagado** | [DIS] |
| IF-08 | SIREN_A / SIREN_F | MEGA 7 / 8 → drivers existentes | 5 V | Paso directo; huellas DNP de pull-up/pull-down | MEGA en reset: pines en alta impedancia. Hoy `setupPins()` los pone en HIGH (`src/AVP-2SIM.cpp:905-906`) | [PEND] E-07 y censo G3–G4 decide si se pueblan las resistencias |
| IF-14 | LED_STATE | MEGA D22 → LED | 5 V | Resistencia + LED | MEGA en reset: apagado | [DIS] DB-5. Lo maneja la MEGA porque D2 es "Pico caído" |
| IF-15 | LED_COM | Pico GPIO → LED | 3.3 V | Resistencia + LED | Pico en reset: apagado | [DIS] |
| IF-16 | 12V_SENSE | 12V_PROT → ADC Pico | divisor a < 3.0 V | Divisor de precisión + RC | — | [DIS]. Diagnóstico de batería baja (E-10) |
| IF-02 | XRST (DNP) | MEGA D24 → Pico RUN; Pico GPIO → MEGA RESET | — | Huellas sin poblar | — | Doc. 2 §2.4: sin reset cruzado en la primera entrega |
| IF-10 | FRAM | Pico SPI0 ↔ FRAM | 3.3 V | FRAM SPI 64 KB (ADR-002) | CS con pull-up: deseleccionada en reset | [DIS] ADR-002 |
| IF-11 | SD (DNP) | Pico SPI0 (CS2) | 3.3 V | Zócalo microSD | — | Nunca autoridad |
| IF-13 | LORA (DNP) | Pico SPI1 + IRQ + RST + 3V3 | 3.3 V | Header | — | Gate L |
| IF-12 | Servicio | USB Pico, SWD Pico (3 pines), USB-B de la MEGA | — | El shield no tapa el USB-B ni el ICSP de la MEGA | VBUS del Pico entra por su diodo a VSYS; la Schottky desde 5V_LOG evita el retorno hacia el buck | [DIS] E-06 |

**Sobre el RP2350** [PEND, verificar contra la hoja de datos y erratas vigentes]: la Entrega 1 registra erratas de GPIO en las primeras revisiones del chip. Regla de diseño para la rev A: **ninguna entrada del Pico depende de su pull-down interno**; donde haga falta un estado definido se pone una resistencia externa.

## 8.6 Asignación preliminar de pines (no final)

### MEGA [VER uso actual / DIS propuesta]

| Pin | Uso actual (referencia) | Evidencia | Propuesta rev A |
|---|---|---|---|
| 0, 1 | `Serial` de depuración (USB) | `AVP2_7.ino:65` | Sin cambio |
| 2 | Receptor RF, INT0 (`RC_RX 0`) | `AVP2_7.ino:103` | Sin cambio (pasa) |
| 3 | RING del SIM800L, INT1 | `AVP-2SIM.h:306` | Queda libre |
| 4 | Detección de suministro | `AVP-2SIM.h:307` | Sin cambio (pasa) |
| 7, 8 | Sirena (`alarm`, `fire`) | `AVP-2SIM.h:308-309` | Sin cambio (pasa) |
| 9 | RST del SIM800L | `AVP2_7.ino:98` | Queda libre |
| 13 | TX a repetidores y LED de módem muerto | §8.0 | Sin cambio (pasa); el uso como LED desaparece |
| 14, 15 | Libres (`Serial3`) | §8.0 | Reserva |
| **16, 17** | Libres (`Serial2`) | Entrega 1 §2.5 | **Bridge (TX2, RX2)** |
| 18, 19 | Libres (`Serial1`; también INT5/INT4) | — | Reserva; se dejan libres para no gastar entradas de interrupción |
| 20, 21 | Libres (I2C) | — | Reserva para memoria externa de la MEGA (DNP, solo si DB-2) |
| **22** | Libre | — | **LED_STATE** |
| 23–25 | Libres | — | Reserva (reset cruzado DNP en 24) |
| 50–53 | SPI, CC1101 si `MODULO_AZUL` | `AVP2_7.ino:90, 237` | Sin cambio (pasa) |
| 62, 63 (A8, A9) | SoftwareSerial del SIM800L | `AVP2_7.ino:94-95` | Quedan libres |

Por qué `Serial2` y no `Serial1`: los dos están libres, pero los pines 18 y 19 son también entradas de interrupción externa. `Serial2` no consume ninguna, y deja INT4/INT5 para entradas futuras (por ejemplo, si DB-6 confirma pánico cableado).

### Pico 2 [DIS]

| Función | GPIO propuesto | Nota |
|---|---|---|
| UART0 TX/RX → módem | GP0 / GP1 | La consola de depuración va por USB CDC |
| UART1 TX/RX → MEGA | GP4 / GP5 | |
| MDM_PWRK | GP2 | |
| MDM_PWR_EN | GP3 | Pull-down externo |
| MDM_SLEEP | GP6 | |
| LED_COM | GP7 | |
| SPI1 (LoRa, DNP) SCK/MOSI/MISO/CS/IRQ/RST | GP10 / GP11 / GP12 / GP13 / GP14 / GP15 | |
| SPI0 FRAM MISO/CS/SCK/MOSI | GP16 / GP17 / GP18 / GP19 | |
| CS microSD (DNP) | GP20 | |
| Reset cruzado hacia la MEGA (DNP) | GP21 | |
| 12V_SENSE | GP26 (ADC0) | |
| Reserva | GP8, GP9, GP22, GP27, GP28 | GP27/28 (ADC) para sentir el riel del módem si E-04 lo pide |

## 8.7 BOM preliminar (candidatos; ninguno validado)

| Bloque | Candidato | Alternativa | Por qué | Estado |
|---|---|---|---|---|
| Coprocesador | Raspberry Pi Pico 2 (módulo) en headers hembra | Montaje castellado (para G6) | Reemplazable en servicio durante el prototipo | [PROP] |
| Traductor de nivel (×6 aprox.) | 74LVC1T45 (TI / Nexperia) | 74AXP1T45 si VMDM = 1.8 V da poco margen | Un solo componente para 1.8, 3.3 y 5 V, dirección fija, Ioff | [DIS] |
| Buck lógica 5 V ≥ 1 A | Familia AP63205 (Diodes) | TPS56xx / MP23xx de entrada ≥ 36 V | Entrada amplia, poco componente | [DIS] verificar hoja |
| Buck módem 5 V ≥ 3 A | LMR33630 (TI) | AP64350 (Diodes) | 3 A continuos, entrada ≥ 36 V | [DIS] verificar hoja |
| Load switch del módem | TPS22965 (≤ 5.7 V, 4 A) en 5V_MDM | P-MOSFET + driver si se alimenta desde 12 V | Corte duro = último nivel de recuperación | [DIS] |
| Polaridad inversa | P-MOSFET ≥ 30 V, ≥ 5 A, RDS(on) bajo | Controlador de diodo ideal | Sin caída de diodo con batería baja | [DIS] |
| TVS entrada | SMBJ16A o equivalente | SMBJ18A | Tensión de trabajo por encima de la carga de plomo-ácido | [DIS] confirmar con E-02 |
| FRAM | Familia MB85RS (RAMXEED/Fujitsu), SPI, 64 KB propuesto (32 KB mínimo) | Familias FM25V / CY15B (Infineon) | Tamaño calculado en ADR-002 (≈ 27 KB para dos bancos) | [DIS] |
| Bulk módem | ≥ 470 µF de baja ESR + cerámicos | — | Ráfagas de transmisión | [CALC] dimensionar con E-04 |
| Conector módem | Header 2.54 mm hembra o cable con conector polarizado (JST-XH) | — | Depende de dónde se monte la portadora (§8.8) | [PEND] |
| Entrada 12 V | Bornera de 5.08 mm, 2 polos, y borne de masa adicional | — | Cable de campo | [DIS] |
| Headers a la MEGA | Headers apilables de la huella R3 (incluye IOREF y SDA/SCL junto a AREF) + doble fila 2×18 | — | Sirven en R2 y R3: los pines extra de R3 quedan sin usar | [DIS] |

No se incluyen todavía números de parte de resistencias, LEDs ni capacitores.

## 8.8 Requisitos mecánicos

- Contorno de la Mega2560: 101.6 × 53.3 mm (huella estándar). El shield no debe superar ese contorno salvo una pestaña para la portadora si §8.8.3 lo decide.
- No tapar ni tocar el conector USB-B, el jack de alimentación ni el ICSP de la MEGA. Zona sin componentes altos sobre la carcasa del USB-B.
- Ubicación de la portadora HAISEN (tres opciones, decide el censo H1–H2):
  1. Montada sobre el shield con separadores, si su tamaño y la altura libre (B9) lo permiten.
  2. Fuera del shield, unida por un cable corto con conector polarizado (recomendada para el prototipo: aleja la antena celular del receptor de 433 MHz y facilita cambiar de portadora).
  3. En un soporte del gabinete.
- Antena celular: separada físicamente del receptor de 433 MHz (prueba E-14) y, si el gabinete es metálico, externa (H1, H3).
- Acceso en servicio: USB del Pico, SWD y los LEDs visibles con el gabinete abierto.
- **Mega "V2"**: no es una revisión oficial con ese nombre (las oficiales son R1, R2 y R3). Hay que confirmar si es un clon y cuál es su huella exacta antes de mandar la placa a fabricar. El shield se diseña con la huella R3, que es compatible con R2.

## 8.9 Puntos de prueba

| TP | Señal | Para qué prueba |
|---|---|---|
| TP1 / TP2 | 12V_IN / 12V_PROT | E-02, E-09, E-10 |
| TP3 | 5V_LOG | E-03, E-05 |
| TP4 | 3V3 del Pico | E-06 |
| TP5 / TP6 | 5V_MDM antes y después del load switch | E-04, C-CL-13 |
| TP7 | Entrada de alimentación de la portadora | E-04 (ráfaga) |
| TP8–TP11 | Bridge: TX2 y RX2 lado MEGA, TX y RX lado Pico | B-03, E-08 |
| TP12–TP15 | Módem: UTX, URX, PWR-K, SLEEP | E-08, C-CL-13 |
| TP16–TP18 | GND en tres zonas (entrada, lógica, módem) | Osciloscopio |
| TP19 / TP20 | Pines 7 y 8 de la MEGA | E-07 |

## 8.10 Qué falta para pasar a esquemático

| # | Falta | Cierra | Quién |
|---|---|---|---|
| 1 | Identificar el regulador de la portadora, el nivel de `UTX`/`URX`, la polaridad de `PWR-K` y la función de `SLEEP` | E-01 + E-08 (banco, sin red) | Erick, con autorización DB-10.3 |
| 2 | Medidas físicas de la portadora y posición de sus conectores | Foto con regla o calibrador | Erick |
| 3 | Confirmar la revisión real de la Mega "V2" | Foto de ambas caras | Erick |
| 4 | DB-2 (controles) y DB-6 (entradas cableadas) | Censo D y E | Erick |
| 5 | Corriente de la sirena y tipo de driver de los pines 7/8 | Censo G | Erick |
| 6 | Hoja de datos exacta de cada candidato de la BOM | Revisión documental | Claude |

Con 1–3 resueltos se puede dibujar el esquemático de la rev A. Las entradas de DB-6 y la memoria de la MEGA pueden quedar como huellas DNP si 4 se retrasa.
