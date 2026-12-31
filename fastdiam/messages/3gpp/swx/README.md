# SWx — TS 29.273

- **C++ namespace:** `fastdiam::swx`
- **Application-ID:** `16777265`
- **Спецификация:** TS 29.273 — SWa / STa / SWd / SWm / SWx / S6b
- **Грамматика:** [projects/fast-diam/generator/sources/ts29273.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29273.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/swx)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ServerAssignmentRequest`](sar.hpp) | 301 | Request |
| [`ServerAssignmentAnswer`](saa.hpp) | 301 | Answer |
| [`MultimediaAuthRequest`](mar.hpp) | 303 | Request |
| [`MultimediaAuthAnswer`](maa.hpp) | 303 | Answer |
| [`RegistrationTerminationRequest`](rtr.hpp) | 304 | Request |
| [`RegistrationTerminationAnswer`](rta.hpp) | 304 | Answer |
| [`PushProfileRequest`](ppr.hpp) | 305 | Request |
| [`PushProfileAnswer`](ppa.hpp) | 305 | Answer |

## Особенности поддержки

Отдельных ограничений поддержки для этого namespace не зафиксировано: используются все сообщения и AVP из указанной грамматики.

Соседние namespace этой спецификации: [`sta`](../sta/README.md), [`swm`](../swm/README.md), [`s6b`](../s6b/README.md).
