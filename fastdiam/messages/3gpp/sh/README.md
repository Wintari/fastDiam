# Sh — TS 29.329 V19.1.0

- **C++ namespace:** `fastdiam::sh`
- **Application-ID:** `16777217`
- **Спецификация:** TS 29.329 — Sh V19.1.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29329.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29329.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/sh)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ShUserDataRequest`](udr.hpp) | 306 | Request |
| [`ShUserDataAnswer`](uda.hpp) | 306 | Answer |
| [`ProfileUpdateRequest`](pur.hpp) | 307 | Request |
| [`ProfileUpdateAnswer`](pua.hpp) | 307 | Answer |
| [`SubscribeNotificationsRequest`](snr.hpp) | 308 | Request |
| [`SubscribeNotificationsAnswer`](sna.hpp) | 308 | Answer |
| [`PushNotificationRequest`](pnr.hpp) | 309 | Request |
| [`PushNotificationAnswer`](pna.hpp) | 309 | Answer |

## Особенности поддержки

TS 29.329 V19.1.0: обновлена существующая Sh (8 сообщений, 23 AVP, 3 Grouped, 10 enum-каталогов / 45 значений, 1 flag-каталог / 2 bits): `Data-Reference` дополнен `ASRegistrationInfo (36)`. Sh-ee (§8: 4 сообщения, 25 AVP, 7 enum, 7 Grouped) **сознательно не реализован** по решению пользователя.

Коллизия имён Cx/Sh: TS 29.329 `User-Data` 702 генерируется как `ShUserDataAvp` (в registry у записи 702 указан alias `Sh-User-Data`); Cx `UserDataAvp` 606 не меняется.
