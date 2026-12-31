# RFC 6733 — accounting messages

- **C++ namespace:** `fastdiam::accounting`
- **Application-ID:** `3`
- **Грамматика:** [rfc6733.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/rfc6733.md)

[← README проекта](../../../../README.md)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`AccountingAnswer`](aca.hpp) | 271 | Answer |
| [`AccountingRequest`](acr.hpp) | 271 | Request |

## Особенности поддержки

ACR/ACA расширены полями `Service-Context-Id`, `Service-Information` и `Experimental-Result` по TS 32.299 V19.0.0; см. также [README namespace `ro`](../../3gpp/ro/README.md) и `docs/coverage-notes.md`.
