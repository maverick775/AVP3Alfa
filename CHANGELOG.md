# Changelog

## [Sin publicar]
- Estructura inicial del repositorio (modelo 2026-11-30): AGENTS.md, documentación v0.2/v0.3 migrada, librería `AVP3Alfa_Bridge` con pruebas de host, esqueletos de MEGA y Pico, CI de compilación sin flasheo.
- Ajuste a instrucciones 2026-12-14: coprocesador ESP32-S3 vs Pico 2 W pendiente (DB-11), `firmware/copro/` con HAL y núcleo portable, prueba de host `test_core`, matriz de coprocesador y registro de decisiones v0.4.
- Motor AT portable `avp3_at` (ADR-003, fases F0 y F1): diálogos de referencia sintéticos y prueba de host `test_at`. Sin conectar al núcleo y sin probar con un módem real.
- Licencia MIT (ADR-004), créditos a Seeed Studio, guía de contribución, política de seguridad y plantillas de issues.
- Diseño de `ModemService` y su contrato `avp3_modem.h`, sin implementación.
