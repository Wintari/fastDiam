# St — TS 29.212 V19.1.0

- **C++ namespace:** `fastdiam::st`
- **Application-ID:** `16777349`
- **Спецификация:** TS 29.212 — Gx / Gxx / Sd / S15 / St V19.1.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29212.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29212.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/st)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`SessionTerminationRequest`](str.hpp) | 275 | Request |
| [`SessionTerminationAnswer`](sta.hpp) | 275 | Answer |
| [`TdfSessionRequest`](tdfsessionrequest.hpp) | 8388637 | Request |
| [`TdfSessionAnswer`](tdfsessionanswer.hpp) | 8388637 | Answer |
| [`TssfNotificationRequest`](tnr.hpp) | 8388731 | Request |
| [`TssfNotificationAnswer`](tna.hpp) | 8388731 | Answer |

## Особенности поддержки

TS 29.212 V19.1.0: 24 сообщения (Gx/Gxx 4+4, Sd 6, St 6, S15 4) в namespace gx/gxx/sd/st/s15; 148 AVP, 38 Grouped, 39 enum-каталогов (163 значения) и 3 flag-каталога (10 bits). Добавлены зависимости TS29.214/32.299/29.061/RFC4006/8506/ETSI/3GPP2; часть dependency-групп RFC4006 оформлена wildcard-placeholder, dependency-enums — open без полного списка значений.

Соседние namespace этой спецификации: [`gx`](../gx/README.md), [`gxx`](../gxx/README.md), [`sd`](../sd/README.md), [`s15`](../s15/README.md).
