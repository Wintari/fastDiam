# S7a / S7d — TS 29.272 V19.6.0

- **C++ namespace:** `fastdiam::s7a`
- **Application-ID:** `16777308`
- **Спецификация:** TS 29.272 — S6a / S6d / S7a / S7d / S13 V19.6.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29272.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29272.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s7a)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`InsertSubscriberDataRequest`](idr.hpp) | 319 | Request |
| [`InsertSubscriberDataAnswer`](ida.hpp) | 319 | Answer |
| [`DeleteSubscriberDataRequest`](dsr.hpp) | 320 | Request |
| [`DeleteSubscriberDataAnswer`](dsa.hpp) | 320 | Answer |
| [`ResetRequest`](rsr.hpp) | 322 | Request |
| [`ResetAnswer`](rsa.hpp) | 322 | Answer |
| [`UpdateVcsgLocationRequest`](uvr.hpp) | 8388638 | Request |
| [`UpdateVcsgLocationAnswer`](uva.hpp) | 8388638 | Answer |
| [`CancelVcsgLocationRequest`](cvr.hpp) | 8388642 | Request |
| [`CancelVcsgLocationAnswer`](cva.hpp) | 8388642 | Answer |

## Особенности поддержки

Отдельных ограничений поддержки для этого namespace не зафиксировано: используются все сообщения и AVP из указанной грамматики.

Соседние namespace этой спецификации: [`s6a`](../s6a/README.md), [`s13`](../s13/README.md).
