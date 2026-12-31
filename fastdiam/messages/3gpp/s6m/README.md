# S6m / S6n — TS 29.336

- **C++ namespace:** `fastdiam::s6m`
- **Application-ID:** `16777310`
- **Спецификация:** TS 29.336 — S6m / S6n / S6t
- **Грамматика:** [projects/fast-diam/generator/sources/ts29336.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29336.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s6m)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`SubscriberInformationRequest`](sir.hpp) | 8388641 | Request |
| [`SubscriberInformationAnswer`](sia.hpp) | 8388641 | Answer |

## Особенности поддержки

TS 29.336: `S6n` не имеет отдельного app-ID и namespace — используется `s6m`. `User-Identifier` 3102 — union опциональных полей двух определений (S6m/S6n и S6t), shared AVP code.

Соседние namespace этой спецификации: [`s6t`](../s6t/README.md).
