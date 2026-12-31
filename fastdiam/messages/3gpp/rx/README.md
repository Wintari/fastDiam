# Rx — TS 29.214 V19.3.0

- **C++ namespace:** `fastdiam::rx`
- **Application-ID:** `16777236`
- **Спецификация:** TS 29.214 — Rx V19.3.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29214.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29214.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/rx)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ReAuthRequest`](rar.hpp) | 258 | Request |
| [`ReAuthAnswer`](raa.hpp) | 258 | Answer |
| [`AaRequest`](aar.hpp) | 265 | Request |
| [`AaAnswer`](aaa.hpp) | 265 | Answer |
| [`AbortSessionRequest`](asr.hpp) | 274 | Request |
| [`AbortSessionAnswer`](asa.hpp) | 274 | Answer |
| [`SessionTerminationRequest`](str.hpp) | 275 | Request |
| [`SessionTerminationAnswer`](sta.hpp) | 275 | Answer |

## Особенности поддержки

TS 29.214 V19.3.0: 8 сообщений (AAR/AAA, RAR/RAA, STR/STA, ASR/ASA) в namespace `rx` (app-id 16777236); 82 AVP, 11 Grouped, 15 enum-каталогов (72 значения), 3 flag-каталога (7 bits). Добавлены зависимости TS29.212/29.061/TS32.299/RFC4006/ETSI; `Reservation-Priority` и `TWAN-Identifier`.
