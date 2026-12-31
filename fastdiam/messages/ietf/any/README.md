# RFC 6733 — application-independent messages

- **C++ namespace:** `fastdiam::any`
- **Application-ID:** любой
- **Грамматика:** [rfc6733.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/rfc6733.md)

[← README проекта](../../../../README.md)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`AccountingAnswer`](aca.hpp) | 271 | Answer |
| [`AccountingRequest`](acr.hpp) | 271 | Request |
| [`AbortSessionAnswer`](asa.hpp) | 274 | Answer |
| [`AbortSessionRequest`](asr.hpp) | 274 | Request |
| [`ErrorAnswer`](errorAnswer.hpp) | — | Error |
| [`ReAuthAnswer`](raa.hpp) | 258 | Answer |
| [`ReAuthRequest`](rar.hpp) | 258 | Request |
| [`SessionTerminationAnswer`](sta.hpp) | 275 | Answer |
| [`SessionTerminationRequest`](str.hpp) | 275 | Request |
| [`ErrorAnswer`](errorAnswer.hpp) | любой | Error |

## Особенности поддержки

RFC 6733 `7.2: generic `answer-message` генерируется как один `fastdiam::any::ErrorAnswer`; пользователь добавляет его в MessageRegistry один раз, а decode находит по E-flag через wildcard-маршрут по app-id и command-code.

Generic `ErrorAnswer` регистрируется в `MessageRegistry` один раз и маршрутизируется по E-flag для произвольных Application-ID/command code; конкретные типы ищутся через `message->as<T>()`.
