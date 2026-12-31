# SLg — TS 29.172 V19.0.0

- **C++ namespace:** `fastdiam::slg`
- **Application-ID:** `16777255`
- **Спецификация:** TS 29.172 — SLg V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29172.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29172.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/slg)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ProvideLocationRequest`](plr.hpp) | 8388620 | Request |
| [`ProvideLocationAnswer`](pla.hpp) | 8388620 | Answer |
| [`LocationReportRequest`](lrr.hpp) | 8388621 | Request |
| [`LocationReportAnswer`](lra.hpp) | 8388621 | Answer |

## Особенности поддержки

TS 29.172 V19.0.0: 4 сообщения (PLR/PLA, LRR/LRA) в namespace `slg` (app-id 16777255); 67 SLg AVP, 18 Grouped, 14 enum-каталогов (55 значений; включая named-Uint32 Area-Type и открытый SLg-Termination-Cause), 7 flag-каталогов (31 bit), плюс 5 reused LCS-AVP из TS32.299. Применён ренейм SLg-Termination-Cause (2548) из-за коллизии с RFC6733; `Area-Identification` исправлен на OctetString; в LRR добавлен пропущенный в CCF AMF-Instance-Id по §6.3.2.
