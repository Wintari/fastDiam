# S9a — TS 29.215 V19.0.0

- **C++ namespace:** `fastdiam::s9a`
- **Application-ID:** `16777319`
- **Спецификация:** TS 29.215 — S9 / S9a / S9a* V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29215.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29215.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s9a)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ReAuthRequest`](rar.hpp) | 258 | Request |
| [`ReAuthAnswer`](raa.hpp) | 258 | Answer |
| [`CcRequest`](ccr.hpp) | 272 | Request |
| [`CcAnswer`](cca.hpp) | 272 | Answer |
| [`TriggerEstablishmentRequest`](ter.hpp) | 8388656 | Request |
| [`TriggerEstablishmentAnswer`](tea.hpp) | 8388656 | Answer |

## Особенности поддержки

TS 29.215 V19.0.0: 16 сообщений (S9 6, S9a 6, S9a* 4) в namespace s9/s9a/s9astar; 9 AVP, 2 Grouped, 4 enum-каталога (7 значений). Попутно исправлено обрезание CCF-полей с квантификаторами в TS29.212/29.214 и добавлены пропущенные Routing-Rule-Install (1081) и 3GPP-Selection-Mode (12).

Соседние namespace этой спецификации: [`s9`](../s9/README.md), [`s9astar`](../s9astar/README.md).
