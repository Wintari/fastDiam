# S6c — TS 29.338

- **C++ namespace:** `fastdiam::s6c`
- **Application-ID:** `16777312`
- **Спецификация:** TS 29.338 — S6c / SGd
- **Грамматика:** [projects/fast-diam/generator/sources/ts29338.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29338.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s6c)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`SendRoutingInfoForSmRequest`](srr.hpp) | 8388647 | Request |
| [`SendRoutingInfoForSmAnswer`](sra.hpp) | 8388647 | Answer |
| [`AlertServiceCentreRequest`](alr.hpp) | 8388648 | Request |
| [`AlertServiceCentreAnswer`](ala.hpp) | 8388648 | Answer |
| [`ReportSmDeliveryStatusRequest`](rdr.hpp) | 8388649 | Request |
| [`ReportSmDeliveryStatusAnswer`](rda.hpp) | 8388649 | Answer |

## Особенности поддержки

Отдельных ограничений поддержки для этого namespace не зафиксировано: используются все сообщения и AVP из указанной грамматики.

Соседние namespace этой спецификации: [`sgd`](../sgd/README.md).
