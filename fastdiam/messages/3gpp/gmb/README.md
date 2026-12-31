# Gmb — TS 29.061 V19.1.0

- **C++ namespace:** `fastdiam::gmb`
- **Application-ID:** `16777223`
- **Спецификация:** TS 29.061 — Gmb / SGmb V19.1.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29061.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29061.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/gmb)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`Rar`](rar.hpp) | 258 | Request |
| [`Raa`](raa.hpp) | 258 | Answer |
| [`AaRequest`](aar.hpp) | 265 | Request |
| [`AaAnswer`](aaa.hpp) | 265 | Answer |
| [`Asr`](asr.hpp) | 274 | Request |
| [`Asa`](asa.hpp) | 274 | Answer |
| [`StRequest`](str.hpp) | 275 | Request |
| [`StAnswer`](sta.hpp) | 275 | Answer |

## Особенности поддержки

TS 29.061 V19.1.0: 14 сообщений (Gmb — 8 в namespace `gmb`, app-id 16777223; SGmb — 6 в `sgmb`, app-id 16777292), 48 AVP, 9 enum-каталогов (19 значений), 2 flag-каталога (3 bits). SGmb-варианты AVP 924/925 локально переименованы в `SGmb-MBMS-GW-SSM-IP-Address` / `SGmb-MBMS-GW-SSM-IPv6-Address` из-за коллизии имён с TS29.468 (коды и тип OctetString сохранены; alias в TS29.230 registry). Scope — только Gmb/SGmb, без Gi/Sgi и RADIUS.

Соседние namespace этой спецификации: [`sgmb`](../sgmb/README.md).
