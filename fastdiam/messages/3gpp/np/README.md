# Np — TS 29.217 V19.0.0

- **C++ namespace:** `fastdiam::np`
- **Application-ID:** `16777342`
- **Спецификация:** TS 29.217 — Np V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29217.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29217.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/np)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`NonAggregatedRuciReportRequest`](nrr.hpp) | 8388720 | Request |
| [`NonAggregatedRuciReportAnswer`](nra.hpp) | 8388720 | Answer |
| [`AggregatedRuciReportRequest`](arr.hpp) | 8388721 | Request |
| [`AggregatedRuciReportAnswer`](ara.hpp) | 8388721 | Answer |
| [`ModifyUecontextRequest`](mur.hpp) | 8388722 | Request |
| [`ModifyUecontextAnswer`](mua.hpp) | 8388722 | Answer |

## Особенности поддержки

TS 29.217 V19.0.0: 6 сообщений (NRR/NRA, ARR/ARA, MUR/MUA) в namespace `np` (app-id 16777342); 14 AVP, 4 Grouped, 2 flag-каталога (33 bits).
