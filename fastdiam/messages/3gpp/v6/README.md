# V6 — TS 29.389 V19.0.0

- **C++ namespace:** `fastdiam::v6`
- **Application-ID:** `16777356`
- **Спецификация:** TS 29.389 — V6 V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29389.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29389.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/v6)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ProseAuthorizationRequest`](par.hpp) | 8388668 | Request |
| [`ProseAuthorizationAnswer`](paa.hpp) | 8388668 | Answer |

## Особенности поддержки

TS 29.389 V19.0.0: 2 сообщения PAR/PAA в namespace `v6` (app-id 16777356); 3 AVP, 2 Grouped, flag-каталог `V2X-Permission-in-VPLMN` (bits 0–1). Dependency `Application-Server` (836) добавлен из TS 32.299. Per-application M-bit overrides (OC-*/DRMP/Load/PC5-RAT-Type) не выражаются глобальной моделью.
