# PC4a — TS 29.344 V19.1.0

- **C++ namespace:** `fastdiam::pc4a`
- **Application-ID:** `16777336`
- **Спецификация:** TS 29.344 — PC4a V19.1.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29344.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29344.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/pc4a)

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
| [`ProseInitialLocationInformationRequest`](psr.hpp) | 8388713 | Request |
| [`ProseInitialLocationInformationAnswer`](psa.hpp) | 8388713 | Answer |

## Особенности поддержки

TS 29.344 V18.1.0: 10 messages, 8 AVP, 3 Grouped, 4 bitmask catalogs; flags 3708 приняты provisional MV (в TS29.344 отсутствуют); per-app M-bit overrides для 5 reused AVP пока не выражаются — отмечено как ограничение.
