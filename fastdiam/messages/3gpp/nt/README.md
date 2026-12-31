# Nt — TS 29.154 V19.0.0

- **C++ namespace:** `fastdiam::nt`
- **Application-ID:** `16777348`
- **Спецификация:** TS 29.154 — Nt / Nta V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29154.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29154.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/nt)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`BackgroundDataTransferRequest`](btr.hpp) | 8388723 | Request |
| [`BackgroundDataTransferAnswer`](bta.hpp) | 8388723 | Answer |

## Особенности поддержки

TS 29.154 V19.0.0: 2 Nt-сообщения (BTR/BTA, namespace `nt`, app-id 16777348) и 4 Nta-сообщения (ECR/ECA, ERR/ERA, namespace `nta`, app-id 16777358); 16 AVP, 6 Grouped, enum Transfer-Request-Type и два bitmask-каталога (Event-Configuration-State, Event-Reporting-Results). Reused AVP добавлены minimal dependency-фрагментами; External-Group-Identifier→External-Identifier, Number-of-UEs разделён с TS 29.336; для Application-Service-Provider-Identity registry исправлен на UTF8String по TS 29.214.

Соседние namespace этой спецификации: [`nta`](../nta/README.md).
