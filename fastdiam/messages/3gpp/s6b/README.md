# S6b — TS 29.273

- **C++ namespace:** `fastdiam::s6b`
- **Application-ID:** `16777272`
- **Спецификация:** TS 29.273 — SWa / STa / SWd / SWm / SWx / S6b
- **Грамматика:** [projects/fast-diam/generator/sources/ts29273.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29273.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s6b)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ReAuthRequest`](rar.hpp) | 258 | Request |
| [`ReAuthAnswer`](raa.hpp) | 258 | Answer |
| [`AaRequest`](aar.hpp) | 265 | Request |
| [`AaAnswer`](aaa.hpp) | 265 | Answer |
| [`DiameterEapRequest`](der.hpp) | 268 | Request |
| [`DiameterEapAnswer`](dea.hpp) | 268 | Answer |
| [`AbortSessionRequest`](asr.hpp) | 274 | Request |
| [`AbortSessionAnswer`](asa.hpp) | 274 | Answer |
| [`SessionTerminationRequest`](str.hpp) | 275 | Request |
| [`SessionTerminationAnswer`](sta.hpp) | 275 | Answer |

## Особенности поддержки

Отдельных ограничений поддержки для этого namespace не зафиксировано: используются все сообщения и AVP из указанной грамматики.

Соседние namespace этой спецификации: [`sta`](../sta/README.md), [`swm`](../swm/README.md), [`swx`](../swx/README.md).
