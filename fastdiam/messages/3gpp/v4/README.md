# V4 — TS 29.388 V19.1.0

- **C++ namespace:** `fastdiam::v4`
- **Application-ID:** `16777355`
- **Спецификация:** TS 29.388 — V4 V19.1.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29388.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29388.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/v4)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ResetRequest`](rsr.hpp) | 322 | Request |
| [`ResetAnswer`](rsa.hpp) | 322 | Answer |
| [`ProseSubscriberInformationRequest`](pir.hpp) | 8388664 | Request |
| [`ProseSubscriberInformationAnswer`](pia.hpp) | 8388664 | Answer |
| [`UpdateProseSubscriberDataRequest`](upr.hpp) | 8388665 | Request |
| [`UpdateProseSubscriberDataAnswer`](upa.hpp) | 8388665 | Answer |
| [`ProseNotifyRequest`](pnr.hpp) | 8388666 | Request |
| [`ProseNotifyAnswer`](pna.hpp) | 8388666 | Answer |

## Особенности поддержки

TS 29.388 V18.1.0: 8 messages в namespace `v4`, 5 V4 AVP, 2 Grouped; `V2X-Subscription-Data` расширен optional `V2X-PC5-Allowed-PLMN` как union с TS 29.272; 2 flag-каталога / 6 bits и 1 enum (PC5-RAT-Type).
