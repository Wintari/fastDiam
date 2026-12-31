# Cx / Dx — TS 29.229

- **C++ namespace:** `fastdiam::cx`
- **Application-ID:** `16777216`
- **Спецификация:** TS 29.229 — Cx / Dx
- **Грамматика:** [projects/fast-diam/generator/sources/ts29229.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29229.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/cx)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`UserAuthorizationRequest`](uar.hpp) | 300 | Request |
| [`UserAuthorizationAnswer`](uaa.hpp) | 300 | Answer |
| [`ServerAssignmentRequest`](sar.hpp) | 301 | Request |
| [`ServerAssignmentAnswer`](saa.hpp) | 301 | Answer |
| [`LocationInfoRequest`](lir.hpp) | 302 | Request |
| [`LocationInfoAnswer`](lia.hpp) | 302 | Answer |
| [`MultimediaAuthRequest`](mar.hpp) | 303 | Request |
| [`MultimediaAuthAnswer`](maa.hpp) | 303 | Answer |
| [`RegistrationTerminationRequest`](rtr.hpp) | 304 | Request |
| [`RegistrationTerminationAnswer`](rta.hpp) | 304 | Answer |
| [`PushProfileRequest`](ppr.hpp) | 305 | Request |
| [`PushProfileAnswer`](ppa.hpp) | 305 | Answer |

## Особенности поддержки

Коллизия имён Cx/Sh: TS 29.329 `User-Data` 702 генерируется как `ShUserDataAvp` (в registry у записи 702 указан alias `Sh-User-Data`); Cx `UserDataAvp` 606 не меняется.
