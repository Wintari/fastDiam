# DDM — TS 29.283 V19.0.0

- **C++ namespace:** `fastdiam::ddm`
- **Application-ID:** `16777351`
- **Спецификация:** TS 29.283 — DDM V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29283.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29283.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/ddm)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`DataPullRequest`](dpr.hpp) | 8388728 | Request |
| [`DataPullAnswer`](dpa.hpp) | 8388728 | Answer |
| [`DataUpdateRequest`](dur.hpp) | 8388729 | Request |
| [`DataUpdateAnswer`](dua.hpp) | 8388729 | Answer |
| [`NotificationDataRequest`](ndr.hpp) | 8388730 | Request |
| [`NotificationDataAnswer`](nda.hpp) | 8388730 | Answer |

## Особенности поддержки

TS 29.283 V19.0.0: 6 сообщений (DPR/DPA, DUR/DUA, NDR/NDA) в namespace `ddm` (app-id 16777351); 16 DDM AVP (Sequence-Number уже из TS29.329), 3 Grouped, 4 непустых flag-каталога (6 bits) и 3 явно пустых (DUA/NDR/NDA-Flags, в релизе нет битов); registry 4513–4515 исправлен на Data/MCVideo-ID/MCData-ID.
