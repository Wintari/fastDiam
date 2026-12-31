# S6a / S6d — TS 29.272 V19.6.0

- **C++ namespace:** `fastdiam::s6a`
- **Application-ID:** `16777251`
- **Спецификация:** TS 29.272 — S6a / S6d / S7a / S7d / S13 V19.6.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29272.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29272.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s6a)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`UpdateLocationRequest`](ulr.hpp) | 316 | Request |
| [`UpdateLocationAnswer`](ula.hpp) | 316 | Answer |
| [`CancelLocationRequest`](clr.hpp) | 317 | Request |
| [`CancelLocationAnswer`](cla.hpp) | 317 | Answer |
| [`AuthenticationInformationRequest`](air.hpp) | 318 | Request |
| [`AuthenticationInformationAnswer`](aia.hpp) | 318 | Answer |
| [`InsertSubscriberDataRequest`](idr.hpp) | 319 | Request |
| [`InsertSubscriberDataAnswer`](ida.hpp) | 319 | Answer |
| [`DeleteSubscriberDataRequest`](dsr.hpp) | 320 | Request |
| [`DeleteSubscriberDataAnswer`](dsa.hpp) | 320 | Answer |
| [`PurgeUeRequest`](pur.hpp) | 321 | Request |
| [`PurgeUeAnswer`](pua.hpp) | 321 | Answer |
| [`ResetRequest`](rsr.hpp) | 322 | Request |
| [`ResetAnswer`](rsa.hpp) | 322 | Answer |
| [`NotifyRequest`](nor.hpp) | 323 | Request |
| [`NotifyAnswer`](noa.hpp) | 323 | Answer |

## Особенности поддержки

Отдельных ограничений поддержки для этого namespace не зафиксировано: используются все сообщения и AVP из указанной грамматики.

Соседние namespace этой спецификации: [`s7a`](../s7a/README.md), [`s13`](../s13/README.md).
