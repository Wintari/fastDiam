# S6t — TS 29.336

- **C++ namespace:** `fastdiam::s6t`
- **Application-ID:** `16777345`
- **Спецификация:** TS 29.336 — S6m / S6n / S6t
- **Грамматика:** [projects/fast-diam/generator/sources/ts29336.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29336.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/s6t)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ConfigurationInformationRequest`](cir.hpp) | 8388718 | Request |
| [`ConfigurationInformationAnswer`](cia.hpp) | 8388718 | Answer |
| [`ReportingInformationRequest`](rir.hpp) | 8388719 | Request |
| [`ReportingInformationAnswer`](ria.hpp) | 8388719 | Answer |
| [`NiddInformationRequest`](nir.hpp) | 8388726 | Request |
| [`NiddInformationAnswer`](nia.hpp) | 8388726 | Answer |

## Особенности поддержки

TS 29.336: `S6n` не имеет отдельного app-ID и namespace — используется `s6m`. `User-Identifier` 3102 — union опциональных полей двух определений (S6m/S6n и S6t), shared AVP code.

Соседние namespace этой спецификации: [`s6m`](../s6m/README.md).
