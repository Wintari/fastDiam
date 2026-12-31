# Sy — TS 29.219 V19.0.0

- **C++ namespace:** `fastdiam::sy`
- **Application-ID:** `16777302`
- **Спецификация:** TS 29.219 — Sy V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29219.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29219.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/sy)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`SessionTerminationRequest`](str.hpp) | 275 | Request |
| [`SessionTerminationAnswer`](sta.hpp) | 275 | Answer |
| [`SpendingLimitRequest`](slr.hpp) | 8388635 | Request |
| [`SpendingLimitAnswer`](sla.hpp) | 8388635 | Answer |
| [`SpendingStatusNotificationRequest`](snr.hpp) | 8388636 | Request |
| [`SpendingStatusNotificationAnswer`](sna.hpp) | 8388636 | Answer |

## Особенности поддержки

TS 29.219 V19.0.0: 6 сообщений (SLR/SLA, SNR/SNA, STR/STA) в namespace `sy` (app-id 16777302); 7 AVP, 2 Grouped, 1 enum (2 значения), 1 flag-каталог (2 bits); registry-тип Policy-Counter-Identifier исправлен на UTF8String.
