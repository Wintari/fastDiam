# MB2-C — TS 29.468 V19.0.0

- **C++ namespace:** `fastdiam::mb2c`
- **Application-ID:** `16777335`
- **Спецификация:** TS 29.468 — MB2-C V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29468.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29468.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/mb2c)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`GcsActionRequest`](gar.hpp) | 8388662 | Request |
| [`GcsActionAnswer`](gaa.hpp) | 8388662 | Answer |
| [`GcsNotificationRequest`](gnr.hpp) | 8388663 | Request |
| [`GcsNotificationAnswer`](gna.hpp) | 8388663 | Answer |

## Особенности поддержки

TS 29.468 V19.0.0: 4 сообщения (GAR/GAA, GNR/GNA) в namespace `mb2c` (app-id 16777335); 34 AVP, 12 Grouped, 6 flag-каталогов (43 bits), 2 enum-каталога; 6 feature bits (Heartbeat, MBMS Cell List, V2X Localized User Plane, FEC, ROHC, IPv4v6) — per-application Feature-List, не глобальный flags-каталог. Reused из TS29.061/29.212/29.214; MBMS-Session-Duration исправлен на OctetString, ROHC-Request/Userplane-Protocol-Result code 3526/3529.
