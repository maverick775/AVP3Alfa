# Créditos y licencias de terceros

## GPRS_SIM900, de Seeed Studio

- Origen: <https://github.com/Seeed-Studio/GPRS_SIM900>, commit `4e57e654735c6fe54fefe623854e99dc771fe96f`.
- Licencia: MIT, Copyright (c) 2015 Seeed Studio. Texto completo en `LICENSES/MIT-Seeed-GPRS_SIM900.txt`.
- Autor original declarado en los archivos: lawliet zou, abril de 2015.
- Fork usado por AVP: `maverick775/AVPxGPRS_SIM900`, que parte de ese commit y añade 38 más.

**Qué aportó.** AVP se construyó sobre esta librería. De ella salieron el manejo inicial del SIM800L, las secuencias de SMS y llamadas y la lectura de la agenda SIM. AVP3Alfa la sustituye porque cambian el módem y el procesador, y porque necesita atender al módem sin esperas.

**Relación con este repositorio.** AVP3Alfa no incluye ni enlaza la librería. El motor `avp3_at` se escribió de nuevo; una comparación automática no encontró líneas largas en común. La librería se consultó para conocer secuencias de comandos y formatos de respuesta. El aviso de licencia se conserva como reconocimiento. Si un PR adapta código de ella, debe citar archivo y commit en la cabecera y mantener el aviso MIT.

**Personas que contribuyeron a la librería antes del fork**, según su historial de git:
Baozhu Zuo, boylesg, Cristian Arrieta, FangShiJian-SeeedStudio, Farid Inawan, frdteknikelektro, Imaduddin A Majid, Jack Shao, Jonas Meyer, Jordi Altayó, juan3211, lambor.fang, Lambor, lanselambor, Matthew, muhammad-saifussalam, nscnm87, nznaza, ortegafernando, Pat Patterson, Sébastien MB, Simon Roehrl, Vlad, Yihui Xiong.

El detalle de qué función aportó cada quien está en `docs/diseno/modem-service.md`, sección 3.

## AVP-2SIM

Firmware anterior de la alarma AVP, del mismo propietario. Es la referencia de comportamiento. Su repositorio es privado y no declara licencia: ningún fragmento entra aquí sin aprobación del propietario.

## Consultadas, sin código incluido

| Proyecto | Licencia | Uso |
|---|---|---|
| TinyGSM | LGPL-3.0 | Comparación de diseño. No copiar código |

## Dependencias futuras

| Componente | Licencia | Estado |
|---|---|---|
| rc-switch (firmware de la MEGA) | LGPL-2.1, según el inventario del LTS | [Pendiente] Arduino la enlaza estáticamente; confirmar obligaciones antes de publicar binarios |
| Pico SDK o ESP-IDF | [Pendiente] | Se registra al fijar la versión (DB-11) |
