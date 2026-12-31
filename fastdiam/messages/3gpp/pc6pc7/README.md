# PC6 / PC7 — TS 29.345 V19.0.0

- **C++ namespace:** `fastdiam::pc6pc7`
- **Application-ID:** `16777340`
- **Спецификация:** TS 29.345 — PC6 / PC7 V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29345.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29345.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/pc6pc7)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ProseAuthorizationRequest`](par.hpp) | 8388668 | Request |
| [`ProseAuthorizationAnswer`](paa.hpp) | 8388668 | Answer |
| [`ProseDiscoveryRequest`](pdr.hpp) | 8388669 | Request |
| [`ProseDiscoveryAnswer`](pda.hpp) | 8388669 | Answer |
| [`ProseMatchRequest`](pmr.hpp) | 8388670 | Request |
| [`ProseMatchAnswer`](pma.hpp) | 8388670 | Answer |
| [`ProseMatchReportInfoRequest`](pir.hpp) | 8388671 | Request |
| [`ProseMatchReportInfoAnswer`](pia.hpp) | 8388671 | Answer |
| [`ProseProximityRequest`](prr.hpp) | 8388672 | Request |
| [`ProseProximityAnswer`](pra.hpp) | 8388672 | Answer |
| [`ProseLocationUpdateRequest`](plr.hpp) | 8388673 | Request |
| [`ProseLocationUpdateAnswer`](pla.hpp) | 8388673 | Answer |
| [`ProseAlertRequest`](alr.hpp) | 8388674 | Request |
| [`ProseAlertAnswer`](ala.hpp) | 8388674 | Answer |
| [`ProseCancellationRequest`](pcr.hpp) | 8388675 | Request |
| [`ProseCancellationAnswer`](pca.hpp) | 8388675 | Answer |

## Особенности поддержки

TS 29.345 V19.0.0: 16 сообщений в namespace `pc6pc7` (app-id 16777340); 68 AVP, 20 Grouped, 5 enum-каталогов (18 значений), 3 flag-каталога (3 bits). По решению пользователя исключены undefined-поля ProSe-Query-Code/ProSe-Response-Code из Discovery-Auth-Request/Response (3 restricted Model B Discovery-Type помечены неподдерживаемыми; PDR/PDA остаются). Исправлены типы по §6.3 (WLAN-Link-Layer-Id, suffix-ranges → Grouped; ProSe-App-Code/App-Mask → OctetString); локальные имена PC6PC7-MAC-Address/PC6PC7-Time-Window с registry alias.
