# AVP3Alfa: investigación para conectar Claude con KiCad vía MCP (v0.1)

Fecha: 2026-11-30 · Autor: Claude (hilo "Configurar entorno local con MCP de KiCad") · Estado: **Propuesta, pendiente de aprobación de Erick**

Alcance: comparar los servidores MCP disponibles para KiCad, recomendar uno y dar pasos de instalación y verificación para el entorno local de Erick. **No se instaló nada en ningún equipo.** Contexto de diseño: shield para Arduino Mega2560 V2 (placa base confirmada por el propietario el 2026-11-30) con módulo A7670G sobre portadora HAISEN y Raspberry Pi Pico 2.

Clasificación de evidencia usada: **[V]** Verificado en doc primaria (README/PyPI/docs oficiales, leídos el 2026-11-30) · **[S]** Fuente secundaria (blog de proveedor, no verificada) · **[P]** Propuesta · **[H]** Hipótesis · **[Pend]** Pendiente de verificar en el equipo.

---

## 1. Resumen ejecutivo

1. **[P] Recomendación:** KiCad **10.0.x** + **KiCad MCP Pro** (`oaslananka/kicad-mcp-pro`, PyPI `kicad-mcp-pro` 4.25.0 del 2026-11-27) conectado a **Claude Code** con alcance de proyecto (`.mcp.json`), arrancando en el perfil por defecto de **solo revisión** (25 herramientas de lectura). Es el proyecto más activo con perfiles de permisos separados (revisión / edición / fabricación), lo que encaja con la regla del proyecto de no hacer cambios sin autorización.
2. **[P] Alternativa:** `mixelpixx/KiCAD-MCP-Server` (MIT, ~3.1k estrellas, KiCad 9.0+) si se necesita que la IA **genere esquemáticos** desde cero. Edita el `.kicad_sch` escribiendo el archivo directamente, con KiCad cerrado para ese esquemático.
3. **[V] Limitación clave de KiCad:** en KiCad 9 y 10 la IPC API oficial **solo cubre el editor de PCB**, solo con la GUI abierta y sin exportación/ploteo. El esquemático vía IPC llega en KiCad 11. Por eso cualquier MCP que "edite esquemáticos" hoy lo hace escribiendo archivos o con `kicad-cli`, no en vivo.
4. **[P] Regla de uso:** la IA propone y revisa (ERC/DRC, BOM, conectividad). Los cambios al diseño se aceptan por commit revisado por Erick. Ninguna salida de fabricación (Gerber/BOM/pick-and-place) se envía a fabricar sin revisión humana. Así lo piden también los propios autores de las herramientas **[V]**.

---

## 2. Qué limita KiCad (base técnica)

| Hecho | Fuente | Clase |
|---|---|---|
| La IPC API existe desde KiCad 9.0 | dev-docs.kicad.org, IPC API (mod. 2026-09-17) | [V] |
| KiCad 9 y 10: plugins IPC solo en el editor de PCB. KiCad 11 añade el editor de esquemáticos | ídem | [V] |
| KiCad 9 y 10: solo se comunica con una instancia GUI abierta. Modo headless vía `kicad-cli` llega en KiCad 11 | ídem | [V] |
| Sin ploteo/exportación por IPC en 9/10 (añadido en 11) | ídem | [V] |
| Socket `api.sock` en el directorio temporal del usuario. Unix socket en macOS/Linux, named pipe en Windows | dev-docs, For Add-on Developers (mod. 2026-09-19) | [V] |
| No abrir varias conexiones a la vez. Los mensajes pueden fallar si KiCad está ocupado (reintentar) | ídem | [V] |
| Librería oficial Python de la IPC API: `kicad-python` (`kipy`) | ídem | [V] |
| La API SWIG (`pcbnew`) está en retirada en favor de IPC. Las docs no dan fecha | ídem | [V] (sin fecha) |
| Ruta del menú para activar la API: las fuentes difieren ("Preferences > Plugins > Enable IPC API Server" según mixelpixx; "Preferences → Scripting → Enable IPC API" según kicad-mcp-kipy) | READMEs de terceros | [Pend] |

**Consecuencia para AVP3Alfa:** el flujo realista hoy es: la IA lee y revisa el esquemático y el PCB, corre ERC/DRC con `kicad-cli` y propone cambios. La edición del esquemático por IA es por archivo y requiere cerrar ese esquemático en KiCad.

---

## 3. Comparativa de servidores MCP

| Servidor | Versión / actividad | Licencia | KiCad | Cómo habla con KiCad | Esquemático | PCB | ERC/DRC | BOM / Gerber | SO | Runtime |
|---|---|---|---|---|---|---|---|---|---|---|
| **oaslananka/kicad-mcp-pro** | 4.25.0 (PyPI, 2026-11-27), 1,349 commits, ~146★ | **Conflicto:** PyPI dice AGPL-3.0-only; GitHub muestra MIT | 10.x (9.x abandonado) | Adaptador propio (detalle IPC/SWIG/kicad-cli en un ADR no leído) | Inspección y conectividad; edición en perfil `build` | Inspección, colocación, ruteo, stackup | Sí, con triage | BOM y Gerber (perfil `release`) | Win/macOS/Linux ("OS Independent") | Python ≥3.13, `uv` |
| **mixelpixx/KiCAD-MCP-Server** | v2.9.0 (README), 952 commits, ~3.1k★ | MIT | 9.0+ (arreglos para 10 en 2.8.x [S]) | SWIG `pcbnew` + IPC experimental (híbrido). Esquemático con `kicad-skip` + escritura S-expression | **Crea y edita** (archivo; esquemático cerrado en KiCad) | Sí (colocación, ruteo, Freerouting vía Java/Docker) | Sí (`kicad-cli`) | Sí + catálogo JLCPCB | Linux (principal), Windows (soportado), macOS (experimental) | Node ≥18 + Python ≥3.11 |
| mixelpixx/Konnect | v0.13.0 [S], beta | AGPL-3.0 + comercial | Solo 10 (IPC) | IPC | ? | Sí | ? | ? | ? | Rust | 
| lamaalrajih/kicad-mcp | Sin releases; último commit oct-2025 [S] | MIT | 9.0+ | Archivos + `kicad-cli` | Solo análisis | Solo análisis | DRC | BOM | Win/macOS/Linux | Python ≥3.10, `uv` |
| mcp-kicad (daedalus) | 0.1.1 (2026-04-10) | MIT | 9.0+ | IPC | No | Solo lectura | No | No | ? | Python ≥3.11 |
| kicad-mcp-kipy | 0.1.3 (2026-08-11), Alpha | MIT | 10.x | IPC (`kipy`) | Lectura + guardar | Lectura + guardar | No | No | Win/macOS/Linux (Windows sin documentar) | Python ≥3.11 |
| Seeed-Studio/kicad-mcp-server | Sin releases [S] | MIT [S] | 8.0+ [S] | `kicad-cli` [S] | Edición experimental [S] | ? | ? | ? | ? | ? |

Notas:
- `whatnick/kicad-mcp-pro` aparece en búsquedas pero no se pudo leer (límite de peticiones). **[H]** Probablemente sea un fork de oaslananka. Descartado hasta verificar.
- Las estrellas y versiones son las mostradas al leer las páginas el 2026-11-30. Dos fuentes secundarias (Cherry Blossom y ProtoFlow) venden productos competidores. Solo se usaron como pistas.

### Criterios de decisión para AVP3Alfa
1. **Seguridad de cambios:** que la IA no pueda modificar el diseño sin un paso explícito. → kicad-mcp-pro (perfiles) > mixelpixx (`KICAD_MCP_OPERATING_MODE=readonly`) > resto.
2. **Mantenimiento activo y versión de KiCad actual (10).** → kicad-mcp-pro, mixelpixx.
3. **Revisión ERC/DRC/BOM del shield.** → kicad-mcp-pro, mixelpixx.
4. **Instalación simple y reproducible.** → kicad-mcp-pro (`uv tool install`) > mixelpixx (Node + Python + PYTHONPATH de KiCad).

---

## 4. Recomendación y por qué [P]

**Principal: KiCad 10.0.x + kicad-mcp-pro + Claude Code.**
- Perfil por defecto de solo lectura (25 herramientas). `build` para ediciones controladas y `release` para fabricación con validación humana **[V] (PyPI)**. Esto encaja con las reglas de autorización del proyecto.
- Comandos `setup` y `doctor` para diagnosticar la instalación **[V]**.
- Riesgos: licencia sin aclarar (AGPL vs MIT). Pérdida o cambio de procedencia (provenance) en PyPI para 3.24.0–3.26.0 **[V]**. Las estimaciones SI/PI/EMC son de primer orden (~5–10 %) **[V]**. **Mitigación:** fijar la versión (`kicad-mcp-pro==4.25.0`), revisar `LICENSE` antes de usar y no confiar en los cálculos SI/EMC para el diseño RF del A7670G.

**Complementaria (opcional): mixelpixx/KiCAD-MCP-Server** solo si Erick quiere que la IA genere un primer esquemático (bloques de alimentación, level shifting MEGA↔Pico, conector a la portadora HAISEN). Usarla en una **rama y copia desechable**, con el esquemático cerrado en KiCad, y revisar el diff.

**No usar dos servidores KiCad a la vez en la misma sesión** **[P]**: la IPC API desaconseja varias conexiones simultáneas **[V]**.

---

## 5. Pasos de instalación y configuración [P] — para ejecutar por Erick

> Pendiente: Erick no ha indicado su sistema operativo. Se dan variantes Windows / macOS / Linux.

### 5.1 Requisitos
1. **KiCad 10.0.x** estable desde kicad.org/download. Verificar: `kicad-cli version`. En Windows `kicad-cli.exe` está en `C:\Program Files\KiCad\10.0\bin\`. **[Pend]** Confirmar que está en el PATH.
2. **uv** (gestor de Python de Astral). Con uv se obtiene Python 3.13 sin tocar el Python del sistema.
   - macOS/Linux: `curl -LsSf https://astral.sh/uv/install.sh | sh`
   - Windows (PowerShell): `powershell -ExecutionPolicy ByPass -c "irm https://astral.sh/uv/install.ps1 | iex"`
   - Verificar: `uv --version`
3. **Claude Code** instalado y con sesión iniciada (`claude --version`).
4. Repositorio del hardware con git (p. ej. `avp3alfa-hw/`), con el proyecto KiCad dentro.

### 5.2 Activar la IPC API en KiCad
1. Abrir KiCad 10 → Preferencias. Buscar la opción **"Enable IPC API" / "Enable KiCad API"** (en *Plugins* o *Scripting*, según la versión) **[Pend]**.
2. Reiniciar KiCad y abrir el proyecto/PCB. La API solo funciona con la GUI abierta **[V]**.

### 5.3 Instalar kicad-mcp-pro (comandos verificados en PyPI)
```bash
uv tool install kicad-mcp-pro==4.25.0
kicad-mcp-pro --version
kicad-mcp-pro setup          # asistente de configuración
kicad-mcp-pro doctor         # diagnóstico: KiCad, kicad-cli, API
```
Opcional, solo para Claude Code: `kicad-mcp-pro setup --agent claude-code` **[V]** (genera la configuración. Revisar lo que escribe antes de aceptarlo).

### 5.4 Registrarlo en Claude Code (alcance de proyecto)
Desde la raíz del repo de hardware (sintaxis verificada en code.claude.com/docs/en/mcp):
```bash
claude mcp add --transport stdio --scope project kicad -- uvx kicad-mcp-pro==4.25.0 --transport stdio
```
Esto crea `.mcp.json` en la raíz (versionable). Contenido esperado:
```json
{
  "mcpServers": {
    "kicad": {
      "command": "uvx",
      "args": ["kicad-mcp-pro==4.25.0", "--transport", "stdio"]
    }
  }
}
```
- La guía de ProtoFlow añade `--env KICAD_MCP_PROJECT_DIR=/ruta/al/proyecto`. **No está confirmado en la doc oficial [S/Pend]**. Usar lo que proponga `kicad-mcp-pro setup`.
- Si se usa `--env`, debe ir separado del nombre por otra opción (p. ej. `--transport stdio`) **[V]**.
- Al abrir Claude Code en ese repo, pedirá aprobar el servidor del `.mcp.json` **[V]**.

### 5.5 Alternativa: Claude Desktop
Editar `claude_desktop_config.json`: macOS `~/Library/Application Support/Claude/`, Windows `%APPDATA%\Claude\`. Añadir el mismo bloque `mcpServers` y reiniciar Claude Desktop. Claude Code no lee este archivo **[S]**.

### 5.6 (Opcional) mixelpixx para generar esquemáticos
```bash
git clone --branch stable https://github.com/mixelpixx/KiCAD-MCP-Server.git
cd KiCAD-MCP-Server
npm install
npm run build
```
La configuración usa `node dist/index.js` con `PYTHONPATH` apuntando al Python de KiCad. Ejemplos en `config/windows-config.example.json` y `config/macos-config.example.json`. Allí la ruta es de KiCad 9.0 y **hay que ajustarla a 10.0 [Pend]**. Empezar con `KICAD_MCP_OPERATING_MODE=readonly`. **No activar `KICAD_MCP_DEV=1`**: guarda logs con rutas y detalles del diseño **[V]**.
```bash
claude mcp add --transport stdio --scope project --env KICAD_MCP_OPERATING_MODE=readonly kicad-mixelpixx -- node /RUTA/ABSOLUTA/KiCAD-MCP-Server/dist/index.js
```

---

## 6. Verificación (criterios de aceptación) [P]

| # | Prueba | Resultado esperado |
|---|---|---|
| V1 | `kicad-cli version` | Imprime 10.0.x |
| V2 | `kicad-mcp-pro doctor` | Sin errores críticos. Detecta KiCad y kicad-cli |
| V3 | `claude mcp list` | `kicad: ... ✔ Connected` |
| V4 | `/mcp` dentro de Claude Code | Lista las herramientas de kicad-mcp-pro (perfil default ≈25) |
| V5 | Pedir a Claude "información del proyecto KiCad" con un proyecto de prueba abierto | Devuelve nombre, hojas y número de símbolos y footprints, que coinciden con lo que muestra KiCad |
| V6 | Pedir ERC y DRC del proyecto de prueba | Mismos conteos que ERC/DRC ejecutado a mano en KiCad |
| V7 | Confirmar que no hubo escritura | `git status` limpio tras V5–V6 en perfil default |

Hacer V1–V7 primero con un **proyecto de prueba desechable** (p. ej. un ejemplo de KiCad), no con el shield real.

---

## 7. Flujo de trabajo propuesto para el shield AVP3Alfa [P]

1. Repo de hardware separado del firmware, o carpeta `hw/` en el repo. Cada cambio de la IA va en rama y PR. Erick aprueba el merge (regla vigente: sin commits/push sin autorización).
2. **Revisión (perfil default):** ERC/DRC, conectividad de nets críticas (UART MEGA↔Pico, UART Pico↔A7670G, alimentación 4V del módulo, pines de PWRKEY/RESET), BOM.
3. **Edición (perfil build):** solo bajo petición explícita y sobre rama.
4. **Fabricación (perfil release):** Gerber/BOM/CPL generados por herramienta, revisados por Erick y revisados contra los requisitos G2 (cuando existan en `v0.3/`).
5. **Fuera del alcance de la IA:** dimensionamiento RF/antena del A7670G, picos de corriente de GSM (~2 A), decisiones de seguridad eléctrica. Las herramientas SI/PI/EMC son orientativas (~5–10 %) **[V]**.
6. Mantener símbolos y footprints propios (portadora HAISEN, Pico 2, header Mega) en una librería del proyecto versionada. **[H]** El outline del shield Mega se puede tomar de plantillas existentes, verificando las medidas contra el plano oficial de Arduino.

---

## 8. Pendientes y riesgos

| Pendiente | Responsable |
|---|---|
| Sistema operativo de Erick (Windows/macOS/Linux) | Erick |
| Ruta exacta del menú para activar la IPC API en KiCad 10 | Verificar al instalar |
| Licencia real de kicad-mcp-pro (AGPL vs MIT): leer `LICENSE` del repo | Claude/Erick |
| `KICAD_MCP_PROJECT_DIR`: confirmar si existe | Ver salida de `setup` |
| Si la IA debe generar esquemáticos (activa la alternativa mixelpixx) | Erick |
| Requisitos G2 del shield (`v0.3/`): aún no existían al redactar esto (solo `07_Censo_Campo_Formulario_v0.3.md`) | Hilo de evaluación |

---

## 9. Fuentes (leídas el 2026-11-30)

Primarias:
- KiCad IPC API: https://dev-docs.kicad.org/en/apis-and-binding/ipc-api
- KiCad IPC API, add-on developers: https://dev-docs.kicad.org/en/apis-and-binding/ipc-api/for-addon-developers/
- Bindings Python kicad-python: https://docs.kicad.org/kicad-python-main/
- Claude Code MCP: https://code.claude.com/docs/en/mcp
- kicad-mcp-pro: https://github.com/oaslananka/kicad-mcp-pro · https://pypi.org/project/kicad-mcp-pro · https://oaslananka.github.io/kicad-mcp-pro
- mixelpixx: https://github.com/mixelpixx/KiCAD-MCP-Server (incl. `config/*.example.json`)
- lamaalrajih: https://github.com/lamaalrajih/kicad-mcp
- mcp-kicad: https://pypi.org/project/mcp-kicad/
- kicad-mcp-kipy: https://pypi.org/project/kicad-mcp-kipy/

Secundarias (proveedores, solo pistas):
- https://www.protoflow.ai/compare/kicad-mcp
- https://www.trycherryblossom.com/blog/kicad-mcp
