# Wx — TS 29.234 V11.2.0

- **C++ namespace:** `fastdiam::wx`
- **Application-ID:** `16777219`
- **Спецификация:** TS 29.234 — Wx / Pr V11.2.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29234.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29234.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/wx)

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

TS 29.234 V11.2.0: покрыты только Wx/Pr; RTR/RTA добавлены по exact-copy Cx §6.4.4 с исключением Public-Identity; недостающие RFC4005 prerequisites добавлены в rfc4005.md; `Charging-Characteristics` приведён к Integer32.

Соседние namespace этой спецификации: [`pr`](../pr/README.md).
