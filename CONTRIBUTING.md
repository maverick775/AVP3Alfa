# Cómo contribuir

*English: issues and pull requests in English are welcome. The main documentation is in Spanish. You can contribute without any hardware: everything in `firmware/copro/core` is tested on a PC.*

AVP3Alfa controla alarmas vecinales. Un error puede dejar a una comunidad sin aviso o activar una sirena sin motivo, por eso las reglas son estrictas.

## Empezar

```sh
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host --output-on-failure
```

Lee `AGENTS.md`: sus reglas de arquitectura y firmware valen para personas y para agentes de IA. El mapa de documentos es `docs/00_indice.md`.

## En qué se puede ayudar sin hardware

- Casos de prueba nuevos para `avp3_at`: respuestas raras, cortadas u hostiles.
- Capturas de otros módems SIMCom, con los números sustituidos.
- Revisión de los ADR en estado PROPUESTO.
- Documentación y traducción.

## Proceso

1. Abre un issue antes de un cambio grande o de formato.
2. Un tema por pull request, con pruebas y la plantilla completa.
3. Firma cada commit con `git commit -s`. Con eso declaras que puedes aportar ese código bajo la licencia del proyecto ([DCO 1.1](https://developercertificate.org/)).
4. El propietario revisa y fusiona.

## Procedencia del código

- Si adaptas código ajeno, cita proyecto, archivo, commit y licencia en la cabecera del archivo, y añádelo a `THIRD_PARTY_NOTICES.md`.
- MIT, BSD y Apache-2.0 suelen poder incorporarse conservando sus avisos. LGPL y GPL se discuten primero en un issue.
- No copies de TinyGSM ni de AVP-2SIM.
- Si usaste una herramienta de IA, dilo en el PR. Respondes por el resultado igual que si lo hubieras escrito.

## Nunca publiques

- Números telefónicos reales, IMEI, ICCID, claves o ubicaciones de equipos.
- Códigos RF de controles reales.
- Fallas de seguridad en un issue público: sigue `SECURITY.md`.

Usa números ficticios como `+520000000001`.

## Pruebas con hardware

Las pruebas con módem, sirena o radio son responsabilidad de quien las hace, con equipo propio. No uses equipos instalados en una comunidad. Reporta placa, módem, firmware (`AT+CGMR`) y SHA probado.
