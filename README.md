# fastDiam

Быстрый C++20-кодек протокола Diameter (RFC 6733): типизированные сообщения из грамматик спек, декодер/энкодер, генератор C++-структур.

| | |
|---|---|
| Slug | `fast-diam` |
| Статус | `design` |
| Стек | C++20, CMake ≥3.26, Python ≥3.11 (генератор) |

## Цель

Дать приложению-серверу Diameter типобезопасный разбор и сборку сообщений без ручного копирования AVP, с явным владением памятью, воспроизводимой генерацией из словаря и предсказуемой обработкой ошибок без исключений и RTTI.

## Статус

Реализованы `fastdiam::core` и сгенерированное покрытие RFC 6733, TS 29.272 (S6a/S6d, S7a/S7d, S13/S13′) и TS 29.273 (SWa/SWa′, STa, SWd/SWd′, SWm, SWx, S6b) и TS 29.228/29.229 (Cx/Dx): 123 заголовка в `fastdiam/avps/{ietf,3gpp,etsi}/` и `fastdiam/messages/{ietf,3gpp}/`. AVP-алиасы имеют суффикс `Avp`, message-алиасы — полное имя команды, enum и Grouped Data — без суффиксов, message Data — полное имя с суффиксом `Data` в namespace интерфейса; registry пользователь собирает сам. Генератор и исходники грамматик находятся в контейнере проекта (`../generator/`).

## Не-цели

- транспорт и фрейминг потока (TCP/SCTP), установление соединений;
- хранение состояния сессий, матчинг Hop-by-Hop, детекция дублей;
- полноценный DRA/relay и политика сетевой маршрутизации;
- реализация всех 3GPP-приложений в первом релизе.

## Шаблон

Файлы тулинга в корне скопированы из `yet-another-cpp-utils` и синхронизированы с общим C++-шаблоном хаба: `.clang-format`, `.clang-tidy`, `.editorconfig`, `.gitattributes`, `.gitignore`, `cppcheckProfile.json`, `cppcheckSuppressions.txt`, `runClangFormat.py`, `runClangTidy.py`, `runCppcheck.py`.

## Checks

`cpp_utils` подтягивается на configure через `FetchContent` с закреплённым commit (`fastdiam::core` линкует `yautils::allocators`, `yautils::expected`, `yautils::reflect` и `yautils::staticHash`). Для офлайн-сборки можно передать путь к локальному checkout: `-DFETCHCONTENT_SOURCE_DIR_CPP_UTILS=<path>`. При `BUILD_TESTING` так же подтягивается GoogleTest `v1.18.0`; тесты — обычные gtest-исполняемые (`GTest::gtest_main`), поэтому проверки активны и в Release.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
python runClangFormat.py
python runClangTidy.py --build-dir build
python runCppcheck.py --build-dir build
```

Проверка свежести сгенерированного заголовка (из контейнера проекта, где лежит `generator/`):

```powershell
python generator/generate.py --check
```

На Windows сборка проверялась MSYS2 clang64: `D:\msys64\clang64\bin` в PATH, C++-компилятор — `clang++` 23.1.8.

## Ссылки

- OpenSpec store: `../spec/openspec/specs/` (id `fast-diam`; спеки проекта живут в контейнере хаба).
