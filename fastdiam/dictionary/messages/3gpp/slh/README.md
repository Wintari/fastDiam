# SLh — TS 29.173

- **C++ namespace:** `fastdiam::slh`
- **Application-ID:** `16777291`
- **Спецификация:** TS 29.173 — SLh

[← README проекта](../../../../../README.md) · [AVP-каталог](../../../avps/3gpp/slh)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`LcsRoutingInfoRequest`](rir.hpp) | 8388622 | Request |
| [`LcsRoutingInfoAnswer`](ria.hpp) | 8388622 | Answer |

## Особенности поддержки

TS 29.173: `Serving-Node` и `Additional-Serving-Node` объединяют optional-поля TS29.336 и TS29.173; `LCS-Capabilities-Sets` остаётся raw `Unsigned32` (его биты делегированы TS 29.002).
