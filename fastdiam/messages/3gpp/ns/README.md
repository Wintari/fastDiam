# Ns — TS 29.153 V19.0.0

- **C++ namespace:** `fastdiam::ns`
- **Application-ID:** `16777347`
- **Спецификация:** TS 29.153 — Ns V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29153.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29153.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/ns)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`NetworkStatusRequest`](nsr.hpp) | 8388724 | Request |
| [`NetworkStatusAnswer`](nsa.hpp) | 8388724 | Answer |
| [`NetworkStatusContinuousReportRequest`](ncr.hpp) | 8388725 | Request |
| [`NetworkStatusContinuousReportAnswer`](nca.hpp) | 8388725 | Answer |

## Особенности поддержки

TS 29.153 V19.0.0: 4 сообщения (NSR/NSA, NCR/NCA) в namespace `ns`; 2 Ns AVP (Grouped Network-Congestion-Area-Report и named Unsigned32 Ns-Request-Type с 2 значениями), feature bits в V19.0.0 нет. Минимальные зависимости: TS 29.217 (Congestion-Level-Range/Value) и TS 29.154 (Network-Area-Info-List).
