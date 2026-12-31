# Pr — TS 29.234 V11.2.0

- **C++ namespace:** `fastdiam::pr`
- **Application-ID:** `16777230`
- **Спецификация:** TS 29.234 — Wx / Pr V11.2.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29234.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29234.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/pr)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`AaRequest`](aar.hpp) | 265 | Request |
| [`AaAnswer`](aaa.hpp) | 265 | Answer |
| [`AbortSessionRequest`](asr.hpp) | 274 | Request |
| [`AbortSessionAnswer`](asa.hpp) | 274 | Answer |
| [`ServerAssignmentRequest`](sar.hpp) | 301 | Request |
| [`ServerAssignmentAnswer`](saa.hpp) | 301 | Answer |

## Особенности поддержки

TS 29.234 V11.2.0: покрыты только Wx/Pr; RTR/RTA добавлены по exact-copy Cx §6.4.4 с исключением Public-Identity; недостающие RFC4005 prerequisites добавлены в rfc4005.md; `Charging-Characteristics` приведён к Integer32.

Соседние namespace этой спецификации: [`wx`](../wx/README.md).
