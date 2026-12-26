# fastDiam

Быстрый C++20-кодек протокола Diameter (RFC 6733): типизированные сообщения, декодер/энкодер, корневой роутинг и генератор C++-структур из грамматики.

| | |
|---|---|
| Slug | `fast-diam` |
| Статус | `design` |
| Стек | C++20, CMake ≥3.26, Python ≥3.11 (генератор) |

## Цель

Дать приложению-серверу Diameter типобезопасный разбор и сборку сообщений без ручного копирования AVP, с явным владением памятью, воспроизводимой генерацией из словаря и предсказуемой обработкой ошибок без исключений и RTTI.

## Статус

Проект на стадии проектирования. Публичный C++-контракт, разбиение на модули, формат грамматики и API роутинга обсуждаются в OpenSpec change `design-diameter-codec` (store `fast-diam`); исходного кода ещё нет.

## Не-цели

- транспорт и фрейминг потока (TCP/SCTP), установление соединений;
- хранение состояния сессий, матчинг Hop-by-Hop, детекция дублей;
- полноценный DRA/relay и политика сетевой маршрутизации;
- реализация всех 3GPP-приложений в первом релизе.

## Шаблон

Файлы тулинга в корне скопированы из `yet-another-cpp-utils` и синхронизированы с общим C++-шаблоном хаба: `.clang-format`, `.clang-tidy`, `.editorconfig`, `.gitattributes`, `.gitignore`, `cppcheckProfile.json`, `cppcheckSuppressions.txt`, `runClangFormat.py`, `runClangTidy.py`, `runCppcheck.py`.

## Checks

Пока нет исходников и CMake-проекта — проверки появятся вместе с первым кодом после утверждения дизайна. Для будущего кода предусмотрены `ctest`, `python runClangFormat.py`, `python runClangTidy.py --build-dir build`, `python runCppcheck.py --build-dir build`.

## Ссылки

- OpenSpec store: `../spec/openspec/specs/` (id `fast-diam`; спеки проекта живут в контейнере хаба).
