# PC2 — TS 29.343 V19.0.0

- **C++ namespace:** `fastdiam::pc2`
- **Application-ID:** `16777350`
- **Спецификация:** TS 29.343 — PC2 V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts29343.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29343.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/pc2)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ProximityActionRequest`](pxr.hpp) | 8388676 | Request |
| [`ProximityActionAnswer`](pxa.hpp) | 8388676 | Answer |
| [`ProximityApplicationRequest`](xar.hpp) | 8388727 | Request |
| [`ProximityApplicationAnswer`](xaa.hpp) | 8388727 | Answer |

## Особенности поддержки

TS 29.343 V19.0.0: 4 сообщения (PXR/PXA, XAR/XAA) в namespace `pc2` (app-id 16777350; legacy 16777337 не привязан); 13 AVP, 3 Grouped, 2 enum-каталога (ProSe-Request-Type 0..13, Metadata-Indicator 0..2). Зависимости TS 29.345 добавлены фрагментом; оба suffix-range AVP смоделированы Grouped по подробной секции (таблица/registry говорят OctetString), именованный конфликт Application→App урегулирован.
