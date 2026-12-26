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

Проект в начале реализации. Сейчас добавлен каркас `libs/core` и типы wire-примитивов; разбор/сборка сообщений, генератор и остальные компоненты — следующие шаги. Актуальные решения ведутся в `designQuestions.md` контейнера проекта в хабе; старый change `design-diameter-codec` не является каноном.

## Не-цели

- транспорт и фрейминг потока (TCP/SCTP), установление соединений;
- хранение состояния сессий, матчинг Hop-by-Hop, детекция дублей;
- полноценный DRA/relay и политика сетевой маршрутизации;
- реализация всех 3GPP-приложений в первом релизе.

## Шаблон

Файлы тулинга в корне скопированы из `yet-another-cpp-utils` и синхронизированы с общим C++-шаблоном хаба: `.clang-format`, `.clang-tidy`, `.editorconfig`, `.gitattributes`, `.gitignore`, `cppcheckProfile.json`, `cppcheckSuppressions.txt`, `runClangFormat.py`, `runClangTidy.py`, `runCppcheck.py`.

## Checks

Нужен установленный CMake-пакет `cpp_utils`: `fastdiam::core` ссылается на `yautils::reflect` (концепты типов значений) и `yautils::allocators` (арена). Укажите путь к его install-префиксу через `CMAKE_PREFIX_PATH`.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_PREFIX_PATH=<cpp-utils-install-prefix>
cmake --build build
ctest --test-dir build --output-on-failure
python runClangFormat.py
python runClangTidy.py --build-dir build
python runCppcheck.py --build-dir build
```

На Windows сборка проверялась MSYS2 clang64: `D:\msys64\clang64\bin` в PATH, C++-компилятор — `clang++` 23.1.8.

## Benchmark

Синтетический замер repeated storage (array vs list): [benchmarks/README.md](benchmarks/README.md). Сборка: `cmake -S . -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release -DFASTDIAM_BUILD_BENCHMARKS=ON`. Запуск: `build-bench/benchmarks/fastdiamRepeatedStorageBenchmark.exe`.

## Ссылки

- OpenSpec store: `../spec/openspec/specs/` (id `fast-diam`; спеки проекта живут в контейнере хаба).
