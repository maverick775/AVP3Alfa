# AVP3Alfa — Objetivos, alcance y documento de traspaso técnico

- Fecha: 2026-11-16.
- Versión documental: 0.1.
- Estado: base de planificación; no es aprobación de esquemático, BOM, PCB ni firmware de producción.
- Propietario del producto: Erick Martínez.
- Destinatario: agente de diseño electrónico y arquitectura/desarrollo de firmware IoT.
- Sistema de origen: AVP-2SIM / Alarma Vecinal Programable.
- Repositorio de referencia: `maverick775/AVP-2SIM`.
- Nombre de esta intervención: **AVP3Alfa**.

## 1. Mandato y resumen ejecutivo

AVP3Alfa es la iniciativa de rediseño integral de la plataforma electrónica y de firmware del sistema AVP. Su primer resultado debe permitir modernizar equipos instalados, conservar y pulir la experiencia de alarma vecinal existente y establecer una base mantenible para AVP3, servicios web y una futura expansión LoRa.

La dirección solicitada por el propietario es aprovechar una intervención física que ya sería necesaria para migrar el subsistema celular. En vez de acumular modificaciones sobre MEGA2560 y SIM800L, se busca instalar una plataforma con mayor margen de recursos, configuración actualizable y capacidades de diagnóstico y recuperación.

La meta comercial es justificar la intervención mediante valor verificable: continuidad funcional, facilidad de mantenimiento, menor personalización manual por cliente y compatibilidad planificada con la siguiente generación del producto.

El horizonte de diseño y soporte propuesto es de 36 meses. No equivale a garantizar disponibilidad de las redes celulares ni ausencia absoluta de fallos. Deben definirse condiciones de instalación, mantenimiento, batería, conectividad, garantía y soporte antes de comercializar esa promesa.

Principio rector: una plataforma de hardware extensible y una entrega de funciones por etapas. No intentar liberar simultáneamente todo el sistema clásico, la plataforma web y la red LoRa.

## 2. Autoridad, fuentes y límites del documento

### 2.1 Base de decisión

Este documento sintetiza las decisiones e intenciones expresadas por el propietario y las propuestas técnicas de la conversación sobre migración celular. No incorpora los archivos adjuntos: el propietario indicó que pertenecen a otra conversación y deben ignorarse.

La adopción del rediseño integral es la dirección de producto solicitada. Las recomendaciones detalladas de arquitectura se identifican como propuestas hasta su revisión y aprobación. No se considera automáticamente aprobada cada recomendación de respuestas anteriores.

### 2.2 Verificación puntual en GitHub

Se consultó directamente el archivo `examples/Programacion/AVP2_7/controles.h` en `refs/heads/lts/integration` el 2026-11-16. GitHub devolvió el blob `23136ebbd7ef193dee8049250ab03a1f6f8622c0`.

Hallazgos concretos de ese archivo:

- El catálogo heredado usa `controles[] PROGMEM`.
- `RC_Control` contiene `codigoA` y `codigoB` de tipo `uint32_t`, etiqueta de 14 bytes y tipo de control de un byte.
- El límite nominal de etiqueta es de 13 caracteres más terminador.
- La lectura se realiza mediante `getRCControl()` y `memcpy_P()`.
- El catálogo versionado es una plantilla sin entradas activas; no representa el número real de controles de clientes.

Esto confirma que migrar controles a configuración persistente aporta mantenibilidad, pero no debe justificarse como liberar un catálogo completo ya residente en SRAM.

No se auditó todo el repositorio en esta entrega. No se verificaron HEAD completo, tags, cierre LTS, submódulos, compilaciones ni estado de banco actual. El agente entrante debe resolverlos antes de derivar cambios. No asumir que un estado de septiembre/octubre sigue vigente.

### 2.3 Evidencia de banco comunicada por el propietario

Candidato disponible: A7670G-LABE en portadora HAISEN/CAT1_A767x, con respuesta `AT+CGMR` reportada como `A110B06A7670M7`.

El banco reportó agenda SIM accesible mediante `CPBS/CPBR`, pero `<alpha>` vacío en eventos SMS/llamada. Estos resultados justifican eliminar la dependencia arquitectónica del alias. No prueban un defecto reconocido por SIMCom ni una limitación de todas las variantes A76XX.

No hay en este documento confirmación de firmware correctivo, homologación VoLTE por operador, operación dual SIM simultánea, calendario de apagado de redes ni longevidad contractual de componentes.

## 3. Problema y justificación de producto

La modernización parte de varios límites del sistema heredado:

1. Dependencia de conectividad 2G y del comportamiento específico del SIM800L.
2. Resolución de contactos y privilegios acoplada al alias entregado por el módem.
3. Recursos y concurrencia restringidos en la plataforma MEGA2560.
4. Configuración de controles vinculada a archivos compilados por instalación.
5. Necesidad de actualizar físicamente las unidades para cambios de componente o arnés.
6. Necesidad futura de administración, eventos y servicios web.

El rediseño no debe conservar las restricciones internas por inercia. Debe conservar el comportamiento y los permisos que el cliente necesita, usando pruebas de compatibilidad y una arquitectura nueva cuando se justifique.

La nueva placa no debe ser simplemente un MEGA más grande ni un módem nuevo con funciones web añadidas sin aislamiento.

## 4. Objetivos y resultados esperados

| ID | Objetivo | Evidencia de cumplimiento |
|---|---|---|
| OBJ-01 | Preservar la alarma clásica | Matriz funcional aprobada y regresión en hardware |
| OBJ-02 | Modernizar comunicaciones | Voz/SMS y datos validados para combinaciones concretas de módem, firmware, SIM y operador |
| OBJ-03 | Desacoplar autorización del módem | Membresía por número completo y directorio local íntegro |
| OBJ-04 | Evitar recompilar por cliente | Contactos, controles y configuración migrables mediante herramientas autorizadas |
| OBJ-05 | Mantener autonomía local | Operación local demostrada sin nube, SD ni servicio celular |
| OBJ-06 | Mejorar servicio de campo | Diagnóstico, trazabilidad y procedimiento de sustitución reproducibles |
| OBJ-07 | Preparar AVP3 | Identidad, configuración y contrato de eventos/comandos definidos |
| OBJ-08 | Preparar LoRa futuro | Interfaces, potencia, espacio y abstracción de transporte documentados |
| OBJ-09 | Soportar un ciclo de 36 meses | Política de mantenimiento, suministro y actualizaciones definida |

## 5. Alcance por niveles de entrega

### 5.1 Primera entrega: AVP clásico modernizado

Dentro del alcance:

- Nueva plataforma de procesamiento y placa de control/adaptación.
- Interfaz celular mediante UART física.
- RF 433 MHz, entradas de pánico/sensores y salidas compatibles con las instalaciones aprobadas.
- Comportamiento de sirena y políticas de activación/rearme que se definan en el contrato de compatibilidad.
- SMS y llamadas entrantes/salientes que requiera el producto.
- Directorio local independiente de `<alpha>` y de la ranura SIM activa.
- Controles configurables sin firmware por cliente.
- Persistencia validada, control de generación y recuperación ante cortes.
- Diagnóstico local, watchdog y control independiente del módem.
- Herramientas para migración, instalación y pruebas.

No asumir que todas las funcionalidades heredadas deben conservarse sin revisión: cualquier cambio visible debe registrarse y aprobarse, no aparecer accidentalmente por el port.

### 5.2 Segunda entrega: servicios AVP3

Preparar desde el diseño y habilitar tras sus gates:

- Identidad y provisión de dispositivo.
- Estado, eventos y diagnóstico remoto.
- Administración segura de configuración.
- Comandos con permisos, protección frente a repetición e idempotencia.
- Actualizaciones autenticadas con recuperación.
- Operación degradada cuando el backend no esté disponible.

La API y un simulador de backend pueden desarrollarse en paralelo para probar interfaces. La disponibilidad de toda la plataforma web no debe bloquear la validación local.

### 5.3 Tercera entrega: LoRa

Preparar expansión eléctrica, mecánica y de firmware. La primera entrega no promete alcance, latencia, cantidad de nodos, malla, LoRaWAN ni un protocolo específico.

Debe decidirse si el futuro caso de uso es sensor–alarma, alarma–alarma o alarma–gateway. Cada uno puede exigir requisitos diferentes.

### 5.4 Fuera del alcance inicial

- Operación urbana masiva certificada.
- Rediseñar a la vez todos los sensores y controles RF.
- Entregar LoRa completo como dependencia del primer producto.
- Convertir SD en requisito de autorización o activación.
- Prometer doble SIM concurrente sin pruebas.
- Ejecutar cambios en equipos de campo o enviar comunicaciones sin aprobación.
- Modificar el release LTS heredado como parte incidental del nuevo proyecto.

## 6. Arquitectura de referencia propuesta

```text
RF / pánico / sensores
          |
          v
+---------------------------------------------+
| Núcleo local de alarma                      |--> Sirena / salidas
| Prioridades y estado deterministas          |
|                                             |
| Directorios y políticas validados en RAM    |
| Contactos / controles / generaciones        |
|                                             |
| Servicios desacoplados                      |
| Configuración / diagnóstico / comunicaciones|
+-------+---------------+-------------+-------+
        |               |             |
 NVM no extraíble    UART física   Expansión futura
 Configuración A/B      |             LoRa
        |           Módem celular
        |
 SD opcional: importación, respaldo y logs

Servicios web: externos; no condicionan la alarma local
```

No se exige todavía uno o varios MCU. Comparar una MCU suficiente frente a una partición con controlador local y coprocesador solo si el análisis de fallos y complejidad lo justifica. Dos procesadores no garantizan independencia si comparten alimentación, estado o bloqueos.

## 7. Diseño electrónico: trabajo requerido

### 7.1 Selección de plataforma

Evaluar candidatos concretos con matriz de selección:

- RAM/Flash útiles con margen, no solo capacidad nominal.
- UART y control de flujo requeridos.
- Captura y temporización RF.
- Interrupciones, temporizadores y PWM necesarios para sirena/salidas.
- Interfaces de NVM y expansión.
- Diagnóstico, programación y recuperación de firmware.
- Seguridad de arranque/actualización y almacenamiento de credenciales.
- Consumo y alimentación de respaldo.
- Disponibilidad, documentación, toolchain y mantenimiento.

ESP32-S3 y familias Cortex-M son candidatos de evaluación, no componentes aprobados. No fijar MCU por familiaridad sin revisar temporización, periféricos y coste total.

### 7.2 Alimentación y protección

Entregables obligatorios:

- Diagrama de potencia y presupuesto por estado.
- Separación y desacoplo de cargas de potencia, radio y lógica.
- Arranque, brownout y comportamiento ante alimentación marginal.
- Respaldo y supervisión de batería.
- Protección de entradas/salidas y conectores según entorno e instalación.
- Control de reset/encendido y, si procede, corte de alimentación del módem.
- Ausencia de retroalimentación no deseada desde USB o programadores.
- Plan de medición de transitorios, consumo y autonomía.

No especificar valores finales sin requisitos de carga, esquema y datos del componente exacto.

### 7.3 Compatibilidad de campo

Antes del esquemático final, censar revisiones de equipo, fuentes, baterías, gabinetes, sirenas, RF, arneses y conectores.

Cada elemento reutilizado necesita un criterio de aceptación. No asumir que una placa nueva garantiza tres años de operación si la batería, fuente o cableado existente no se evalúan.

### 7.4 Interfaces

Crear un ICD con: pin, dirección, función, tensión, tolerancia, estado durante reset, polaridad, corriente, protección y comportamiento ante desconexión.

Especial atención a niveles entre MCU, portadora celular y periféricos heredados. No aplicar señales de 5 V a una nueva plataforma sin verificar tolerancia y adaptación.

## 8. Firmware: estructura y reglas

### 8.1 Separación de responsabilidades

Módulos propuestos:

- `AlarmCore`: estados, admisión, rearme y prioridades.
- `LocalIO`: RF, pánico, sensores y salidas.
- `Directory`: contactos, controles y resolución exacta.
- `ConfigStore`: transacciones, generaciones y recuperación.
- `ModemService`: transporte AT, parser, URC y perfiles.
- `ConnectivityManager`: estados y recuperación de servicios.
- `CloudService`: protocolo, colas, confirmaciones y credenciales.
- `Diagnostics`: métricas, errores y registros acotados.
- `UpdateManager`: instalación autorizada y recuperación.

Son límites conceptuales; no imponer clases, RTOS o estructura de carpetas antes de seleccionar plataforma y analizar concurrencia.

### 8.2 Requisitos de ejecución

- Sin esperas indefinidas por módem, red, SD o nube.
- Presupuesto explícito para servicio UART, RF y entradas locales.
- ISR cortas; no acceder a archivos ni procesar comandos AT desde una ISR.
- Buffers, colas y reintentos acotados.
- Watchdog que supervise progreso; alimentarlo no equivale a demostrar disponibilidad.
- Sin reinicios globales como respuesta rutinaria a falta de saldo o backend caído.
- Núcleo de alarma disponible durante diagnóstico y recuperación celular.
- Definir comportamiento durante actualización: estado de salidas, ventana de mantenimiento y recuperación.

Objetivos heredados de partida: evitar pausas continuas locales superiores a 50–100 ms y resolver eventos celulares normales en una experiencia de aproximadamente 2–3 s. Deben convertirse en requisitos medibles separados por interfaz; no son garantías actuales ni límites suficientes para UART rápida o captura de pulsos RF.

### 8.3 Memoria

Mantener asignaciones acotadas y evitar memoria dinámica no controlada en operación continua. Para el núcleo crítico, preferir estructuras y buffers estáticos.

Definir expresamente si se permite asignación durante inicialización y qué hacen el SDK y las librerías. No afirmar que una plataforma mayor cumple automáticamente `sin malloc/new/String`.

El umbral AVR anterior de stack libre de 500–600 B es contexto heredado, no criterio suficiente para la nueva plataforma. Establecer márgenes por tarea, ISR y subsistema, con medición bajo estrés.

## 9. Datos, autorización y seguridad

### 9.1 Separación obligatoria

1. Identificación: número presentado por la red.
2. Membresía: coincidencia E.164 íntegra contra directorio válido.
3. Autorización: rol y política aplicables a la acción.
4. Autenticación criptográfica: propiedad separada; CLI/SMS no la proporcionan.

Prohibido autorizar por alias no vacío, sufijo local, CRC o hash truncado. Prefiltros solo pueden reducir búsquedas; la aceptación necesita comparación completa.

Errores, truncamientos, timeouts y datos ambiguos no conceden permisos. Un problema del directorio celular no debe deshabilitar indiscriminadamente las entradas locales.

### 9.2 Modelo de datos

Separar tablas de contactos, controles, relaciones y políticas. Incorporar identificadores estables, versión de esquema, generación, límites e integridad.

No congelar todavía prefijos ni rangos de roles: el contexto menciona `*`, `!`, `#` y rangos reservados, pero han existido variantes históricas. Auditar la política vigente y obtener aprobación del propietario antes de codificarla.

Dimensionamiento inicial para estudiar: al menos la población heredada de 200–250 contactos; número máximo de controles por confirmar mediante censo. No interpretar la plantilla vacía de GitHub como capacidad ni población real.

### 9.3 Fuente de verdad

Propuesta AVP3Alfa:

- Configuración local versionada: fuente operativa.
- RAM: representación validada para consultas.
- Nube: canal autorizado de administración y sincronización.
- SIM: identidad/conectividad; agenda solo como origen de migración o compatibilidad definida.
- SD: medio auxiliar, nunca una autoridad implícita.

Definir precedencia, conflictos y comportamiento offline antes de implementar sincronización.

### 9.4 Persistencia y revocaciones

Diseñar imágenes A/B o mecanismo equivalente con recuperación probada. Un banco antiguo íntegro puede seguir siendo inseguro si resucita un usuario eliminado.

Probar cortes antes, durante y después de cambios de permisos. No restaurar automáticamente una configuración antigua si invalida revocaciones.

CRC detecta determinadas corrupciones accidentales; no autentica importaciones. Paquetes externos y comandos privilegiados necesitan un esquema de autenticidad y protección frente a repetición adecuado.

La capacidad de actualizar por entidades autorizadas y verificar imágenes es consistente con la base de ciberseguridad IoT de NIST; usarla como referencia, no como afirmación de certificación. [web:584]

## 10. Conectividad y continuidad

A7670G-LABE es candidato de banco, no selección industrial cerrada. Revisar modelo exacto, portadora, firmware, bandas, servicios y canal de suministro.

Gates celulares:

- Entrantes y salientes de SMS/voz.
- Llamadas demostradas en LTE cuando esa sea la prestación requerida, sin depender inadvertidamente de fallback.
- Provisión y compatibilidad con cada operador/SIM aprobados.
- Datos y operación simultánea cuando aplique.
- Recuperación tras pérdida de cobertura, saldo, suspensión y fallo de módem.
- Persistencia de configuración tras reinicios.

Doble SIM no equivale a dos radios ni a redundancia independiente. SMS y datos del mismo módem comparten puntos de fallo. Documentar dependencias de energía, radio, operador y backend.

No comprometer calendarios de apagado de redes ni soporte de firmware a partir de rumores o documentación de otra región. Exigir evidencia primaria específica y registrar incertidumbres.

## 11. Estrategia de actualización en campo

El producto incluye la intervención, no solo la PCB.

Procedimiento objetivo:

1. Identificar unidad y revisión.
2. Respaldar y verificar contactos, controles y políticas.
3. Revisar fuente, batería, salidas y cableado.
4. Instalar hardware aprobado.
5. Importar configuración con conteos y validación.
6. Probar cada función crítica y permisos.
7. Probar energía, red y recuperación.
8. Registrar versiones, operadora, serie y evidencias.
9. Entregar acta y guía de uso/mantenimiento.

Definir contingencia de visita para no dejar un equipo inutilizado: unidad de sustitución aprobada o recuperación controlada. No imponer rollback a firmware antiguo si entra en conflicto con decisiones de release o seguridad.

## 12. Roadmap y gates

| Etapa | Entregables | Condición para avanzar |
|---|---|---|
| E0 — Definición | PRD, alcance inicial, matriz de funciones y promesa de soporte | Aprobación del propietario |
| E1 — Base y censo | SHA/submódulos, inventario de interfaces y revisiones instaladas | Compatibilidad y exclusiones explícitas |
| E2 — Riesgos tecnológicos | Comparación MCU/módem/NVM, pruebas de potencia y voz LTE | Riesgos críticos viables y documentados |
| E3 — Arquitectura | Bloques, ICD, modelo de datos, amenazas y estrategia de actualización | Revisión técnica aprobada |
| E4 — Prototipo | Esquemático/BOM/placa o montaje de ingeniería y núcleo clásico | Funciones locales completas y medibles |
| E5 — Validación | Concurrencia, cortes, fallos, seguridad y pruebas prolongadas | Sin fallos críticos abiertos |
| E6 — Piloto | Instalaciones representativas y soporte supervisado | Métricas y costes aceptados |
| E7 — Producción | Pruebas de fábrica, instalación, reposición y trazabilidad | Proceso repetible |
| E8 — Servicios AVP3 | Backend y comandos seguros | Validación independiente de seguridad/recuperación |
| E9 — LoRa | Caso de uso y red definidos | Gate propio, sin bloquear releases anteriores |

No asignar fechas comprometidas antes de completar E0–E2. La cronología depende de pruebas y recursos, no solo de disponibilidad de agentes de programación.

El cierre LTS heredado debe mantenerse separado. AVP3Alfa no autoriza merges, tags ni cambios de alcance sobre ese release.

## 13. Plan mínimo de validación

| Dominio | Escenarios obligatorios |
|---|---|
| Función local | RF, pánico, sensores, sirena, prioridades y rearme |
| Concurrencia | Ráfagas UART y eventos RF durante SMS, llamadas y datos |
| Energía | Corte en cada fase de escritura/actualización, batería baja y transitorios de carga |
| Directorio | Desconocidos, duplicados, sufijos iguales, roles inconsistentes y revocaciones |
| Red | Sin servicio, recuperación, suspensión/saldo y backend no disponible |
| Almacenamiento | Configuración inválida, SD ausente y memoria externa no responsiva |
| Seguridad | Repetición, paquete no autorizado, versión antigua y cambio de identidad |
| Campo | Migración correcta, arnés incompatible, instalación fallida y sustitución |

Registrar latencias locales/celulares por separado, máximos y percentiles, pérdidas, reinicios, tiempos de recuperación y márgenes de memoria. Asociar evidencias a revisión de PCB, BOM, SHA de firmware y configuración de banco.

Pruebas cortas y soak inicial son filtros, no demostración estadística de tres años de fiabilidad. Definir campaña ambiental, EMC/preconformidad y requisitos regulatorios según el producto y mercado efectivamente elegidos.

## 14. Riesgos y decisiones pendientes

| ID | Riesgo/decisión | Acción requerida |
|---|---|---|
| R01 | Alcance excesivo | Congelar experiencia clásica inicial |
| R02 | Voz LTE no interoperable | Operador + FAE + banco con SKU/build exactos |
| R03 | Regresión RF/sirena | Medir concurrencia y no bloquear núcleo |
| R04 | Potencia o batería insuficientes | Presupuesto y validación en condiciones adversas |
| R05 | Configuración incorrecta o antigua | Transacciones, generaciones y migración verificada |
| R06 | Actualización inutiliza equipo | Recuperación y política anti-retroceso probadas |
| R07 | Variantes de campo | Censo y kits de compatibilidad |
| R08 | Coste recurrente inviable | Modelo de 36 meses con visitas/reposiciones |
| R09 | Dependencia de componentes | BOM trazable y estrategia de sustitución |
| R10 | Seguridad de nube y credenciales | Modelo de amenazas y provisión |
| R11 | Redundancia solo nominal | Mapa de dependencias compartidas |
| R12 | Roles heredados contradictorios | Auditoría de código y aprobación de política |

Decisiones aún no tomadas: MCU, RTOS/bare metal, partición de procesadores, módem de producción, NVM, SD, interfaces LoRa, autonomía requerida, máximos de usuarios/controles, requisitos ambientales, régimen de actualización y alcance comercial de soporte.

## 15. Entregables que debe producir el agente entrante

1. Inventario de evidencias y preguntas con estado: verificado / reportado / propuesto / pendiente.
2. PRD con requisitos medibles y exclusiones.
3. Auditoría breve del legado: conservar, encapsular, reimplementar o retirar.
4. Matriz de MCU, módem y almacenamiento con fuentes primarias.
5. Diagrama de bloques y documento de interfaces.
6. Presupuesto de potencia, RAM, Flash, tareas y latencias.
7. Esquema de configuración y protocolo de migración.
8. Modelo de amenazas y actualización/recuperación.
9. Esquemático, BOM y revisión de diseño antes de PCB.
10. Plan de firmware incremental con pruebas host y de hardware.
11. Plan de fabricación, instalación, piloto y mantenimiento.
12. ADR por decisión relevante y registro de riesgos actualizado.

## 16. Encargo inicial al siguiente agente

> Retoma AVP3Alfa como una modernización integral de plataforma para equipos AVP instalados. Tu primer objetivo es preservar la experiencia clásica con autonomía local y crear una base preparada para AVP3/Web Services y LoRa futuro. No comiences por seleccionar una placa comercial ni por portar todo el código.
>
> Primero identifica la base real del repositorio y submódulos, lee las reglas de contribución y documenta la matriz funcional. Audita interfaces físicas y solicita los datos faltantes de fuente, batería, sirena, RF, gabinete y arneses. Presenta alternativas de arquitectura con riesgos, coste relativo y pruebas necesarias. Distingue hechos verificados de resultados de banco reportados y propuestas.
>
> Elimina la dependencia de `<alpha>` para autorizar. Conserva comparación completa de números, permisos y revocaciones. Evita que módem, nube o SD bloqueen la alarma. Prepara configuración local versionada y actualizaciones recuperables.
>
> No modifiques LTS, no flashees equipos, no actives cargas, no envíes SMS/llamadas y no publiques cambios en GitHub sin la aprobación correspondiente. La primera entrega debe ser arquitectura y plan de reducción de riesgos, no una PCB final.

## 17. Criterio de éxito

AVP3Alfa habrá cumplido su primera misión cuando pueda instalarse de forma repetible en una población definida de equipos, conservar las funciones y permisos aprobados, operar localmente sin servicios externos y demostrar conectividad y recuperación con evidencia trazable.

Su preparación para AVP3 se comprobará mediante interfaces y funciones ensayadas; no por conectores sin especificación. La promesa de 36 meses se sostendrá en diseño, suministro, mantenimiento y soporte definidos, no únicamente en un módem nuevo.
