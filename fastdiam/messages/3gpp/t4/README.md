# T4 — TS 29.337 V19.0.0

- **C++ namespace:** `fastdiam::t4`
- **Application-ID:** `16777311`
- **Спецификация:** TS 29.337 — T4 V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29337.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29337.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/t4)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`DeviceTriggerRequest`](dtr.hpp) | 8388643 | Request |
| [`DeviceTriggerAnswer`](dta.hpp) | 8388643 | Answer |
| [`DeliveryReportRequest`](drr.hpp) | 8388644 | Request |
| [`DeliveryReportAnswer`](dra.hpp) | 8388644 | Answer |

## Особенности поддержки

TS 29.337 V19.0.0: 4 сообщения (DTR/DTA, DRR/DRA) в namespace `t4`; 4 собственных AVP, 4 enum-каталога (SM-Delivery-Outcome-T4, Absent-Subscriber-Diagnostic-T4, Trigger-Action, MTC-Error-Diagnostic); Serving-Node/Additional-Serving-Node расширены шестью SMSF-полями как union с TS 29.336. `Old-Rference-Number`→`Old-Reference-Number`, `SMS-Application-Port-ID`→`Application-Port-Identifier`; DRMP M-bit override и feature bit остаются зафиксированными ограничениями.
