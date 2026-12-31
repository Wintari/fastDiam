# RFC 6733 — base messages

- **C++ namespace:** `fastdiam::common`
- **Application-ID:** `0`
- **Грамматика:** [rfc6733.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/rfc6733.md)

[← README проекта](../../../../README.md)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`CapabilitiesExchangeAnswer`](cea.hpp) | 257 | Answer |
| [`CapabilitiesExchangeRequest`](cer.hpp) | 257 | Request |
| [`DisconnectPeerAnswer`](dpa.hpp) | 282 | Answer |
| [`DisconnectPeerRequest`](dpr.hpp) | 282 | Request |
| [`DeviceWatchdogAnswer`](dwa.hpp) | 280 | Answer |
| [`DeviceWatchdogRequest`](dwr.hpp) | 280 | Request |

## Особенности поддержки

RFC 6733: `Inband-Security-Id` имеет MUST M; `Proxy-Info` CCF содержит `*[ AVP ]`; source citations первых 18 AVP и 3 групп исправлены. V-бит с Vendor-ID 0 отклоняется; P-бит проверяется по PXY metadata.

`Failed-AVP` (279) и `QoS-Parameters` (576) — wildcard-only AVP: их payload моделируется как raw `OctetString` (`view()` → span), а не как Grouped Data-структура. На wire они остаются Grouped TLV. `FailedAvpAvp::ValueType` и `QosParametersAvp::ValueType` равны `OctetString`.
