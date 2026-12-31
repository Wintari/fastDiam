# Sc — TS 29.330 V19.0.0

- **C++ namespace:** `fastdiam::sc`
- **Application-ID:** `16777363`
- **Спецификация:** TS 29.330 — Sc V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29330.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29330.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/sc)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`UserDataRequest`](udr.hpp) | 306 | Request |
| [`UserDataAnswer`](uda.hpp) | 306 | Answer |
| [`ProfileUpdateRequest`](pur.hpp) | 307 | Request |
| [`ProfileUpdateAnswer`](pua.hpp) | 307 | Answer |

## Особенности поддержки

TS 29.330 V18.1.0: 4 сообщения (UDR/UDA, PUR/PUA), новых AVP нет; `Sh-User-Data` (702) используется вместо `User-Data` (606).
