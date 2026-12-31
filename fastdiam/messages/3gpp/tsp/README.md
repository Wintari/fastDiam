# Tsp — TS 29.368 V19.0.0

- **C++ namespace:** `fastdiam::tsp`
- **Application-ID:** `16777309`
- **Спецификация:** TS 29.368 — Tsp V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29368.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29368.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/tsp)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`DeviceActionRequest`](dar.hpp) | 8388639 | Request |
| [`DeviceActionAnswer`](daa.hpp) | 8388639 | Answer |
| [`DeviceNotificationRequest`](dnr.hpp) | 8388640 | Request |
| [`DeviceNotificationAnswer`](dna.hpp) | 8388640 | Answer |

## Особенности поддержки

TS 29.368 V19.0.0: 4 сообщения (DAR/DAA, DNR/DNA) в namespace `tsp`; 12 Tsp AVP (3 Grouped, 4 Enumerated; `Priority-Indication` и `Application-Port-Identifier` общие с TS 29.336), 3 enum-каталога и flag-каталог `Feature-Supported-In-Final-Target`. `External-Id` из 29.368 трактуется как существующий `External-Identifier` (3111); `MTC-Error-Diagnostic` и `Validity-Time` добавлены минимальными зависимостями (TS 29.337 / RFC 4006).
