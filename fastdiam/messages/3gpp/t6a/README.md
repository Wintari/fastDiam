# T6a / T6b — TS 29.128 V19.2.0

- **C++ namespace:** `fastdiam::t6a`
- **Application-ID:** `16777346`
- **Спецификация:** TS 29.128 — T6a / T6b V19.2.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29128.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29128.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/t6a)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ConfigurationInformationRequest`](cir.hpp) | 8388718 | Request |
| [`ConfigurationInformationAnswer`](cia.hpp) | 8388718 | Answer |
| [`ReportingInformationRequest`](rir.hpp) | 8388719 | Request |
| [`ReportingInformationAnswer`](ria.hpp) | 8388719 | Answer |
| [`ConnectionManagementRequest`](cmr.hpp) | 8388732 | Request |
| [`ConnectionManagementAnswer`](cma.hpp) | 8388732 | Answer |
| [`MoDataRequest`](odr.hpp) | 8388733 | Request |
| [`MoDataAnswer`](oda.hpp) | 8388733 | Answer |
| [`MtDataRequest`](tdr.hpp) | 8388734 | Request |
| [`MtDataAnswer`](tda.hpp) | 8388734 | Answer |

## Особенности поддержки

TS 29.128 V19.2.0: 10 сообщений (CIR/CIA, RIR/RIA, CMR/CMA, ODR/ODA, TDR/TDA) в namespace `t6a`; 37 собственных AVP, 9 Grouped-форматов, 4 named Unsigned32 enum-каталога и 2 flag-каталога (CMR-Flags, TDA-Flags). Monitoring-Event-Configuration/Report расширены T6a/T6b-полями как union с TS 29.336; Terminal-Information не менялся. APN-Rate-Control-Status восстановлен из TS 29.274 Figure 8.38-10; `OctetSstring`→`OctetString`, `** Proxy-Info`→`*[ Proxy-Info ]`, `Number-of-UE-*` приведены к TS 29.230; feature bits MONTE/NIDD/Filtering/Extended Reference IDs описаны, но не добавлены глобальным flags-каталогом (Feature-List разделяется всеми приложениями).
