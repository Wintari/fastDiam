# fastDiam

C++20-библиотека для типизированной работы с Diameter. Сообщения, AVP, Grouped-структуры, enum и bitmask-типы генерируются из reviewed-грамматик RFC 6733 и 3GPP. Декодер и энкодер header-only, без исключений и RTTI.

[Возможности](#возможности) · [Быстрый старт](#быстрый-старт) · [Примеры](#примеры) · [Поддерживаемые интерфейсы](#поддерживаемые-интерфейсы) · [Бенчмарки](#бенчмарки) · [Checks](#checks)

| | |
| --- | --- |
| Язык | C++20 |
| Поставка | header-only, CMake ≥ 3.26 |
| Сгенерировано | 668 заголовков: 1811 AVP, 420 Grouped, 298 message definitions |
| Грамматики | RFC 6733, RFC 4006 и 3GPP Rel-19 |
| Тесты | GoogleTest 1.18 + CTest |

## Возможности

- **Типизированная грамматика.** Сообщения, AVP, Grouped-, enum- и bitmask-значения — обычные C++ типы с метаданными кодов и флагов.
- **Безопасный разбор.** `decodeMessage<T>` проверяет Diameter header, кардинальность и флаги AVP и возвращает первую типизированную ошибку, не теряя уже разобранные поля.
- **Кодирование без скрытых аллокаций.** `encodedSize(message)` и `encode(message, output)` пишут в предоставленный буфер.
- **Arena-владение.** Результат декодирования владеет arena, в которой размещены строки, grouped-структуры и repeated-поля. Можно передать свой `BlockSource`.
- **Статическая маршрутизация.** `MessageRegistry<...>` и `decode<Registry>` выбирают тип по Application-ID, command code и kind; есть generic `fastdiam::any::ErrorAnswer` для `answer-message`.
- **Генератор.** Reviewed-грамматики и dependency registry проверяются командами `generate.py --check --strict-registry`.

## Быстрый старт

Нужны компилятор C++20 (проверено на clang 23.1.8), CMake ≥ 3.26 и Ninja. Python ≥ 3.11 нужен только для перегенерации грамматик.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Для подключения из CMake добавьте репозиторий как подпроект и слинкуйте цель `fastdiam::generated` (она включает и core, и сгенерированные сообщения; для core без сообщений есть `fastdiam::core`):

```cmake
add_subdirectory(path/to/fastdiam)
target_link_libraries(my_app PRIVATE fastdiam::generated)
```

При первом configure CMake подтягивает закреплённый commit `yet-another-cpp-utils` через FetchContent. Для офлайн-сборки укажите `-DFETCHCONTENT_SOURCE_DIR_CPP_UTILS=<path>`. Тестовые цели подключаются при `BUILD_TESTING=ON` (см. `CMakeLists.txt`).

## Примеры

### Декодирование входящего сообщения

```cpp
#include <fastdiam/core/decode.hpp>
#include <fastdiam/messages/3gpp/s6a/ulr.hpp>

#include <cstddef>
#include <iostream>
#include <span>

void printOrigin(std::span<const std::byte> wire)
{
    auto [request, error] =
        fastdiam::decodeMessage<fastdiam::s6a::UpdateLocationRequest>(wire);

    if (error or not request)
    {
        return;  // error — типизированный fastdiam::ErrorPtr
    }

    std::cout << request->originHost->view() << '\n'
              << request->userName->view() << '\n';
}
```

`error` имеет тип `ErrorPtr`; конкретную ошибку можно получить через `error->as<fastdiam::...>()`. При частично валидном payload сообщение и ошибка могут присутствовать одновременно.

### Кодирование ответа

```cpp
#include <fastdiam/core/encode.hpp>
#include <fastdiam/messages/3gpp/s6a/ula.hpp>

#include <cassert>
#include <string_view>
#include <vector>

std::vector<std::byte> makeUpdateLocationAnswer(std::string_view session)
{
    auto answer = fastdiam::s6a::UpdateLocationAnswer::create(0x11223344U, 0x55667788U);
    if (not answer)
    {
        return {};
    }

    answer->sessionId        = fastdiam::UTF8String {session};
    answer->authSessionState = fastdiam::AuthSessionState::NoStateMaintained;
    answer->originHost       = fastdiam::DiameterIdentity {"hss.example.com"};
    answer->originRealm      = fastdiam::DiameterIdentity {"example.com"};
    answer->resultCode       = fastdiam::ResultCode::DiameterSuccess;

    std::vector<std::byte> wire(fastdiam::encodedSize(*answer));
    const auto written = fastdiam::encode(*answer, wire);
    assert(written == wire.size());
    return wire;
}
```

`create` принимает hop-by-hop и end-to-end ID и возвращает `MessagePtr`; пустой указатель означает ошибку создания. `encode` возвращает число записанных байт; размер буфера должен быть не меньше `encodedSize(*answer)`.

### Статическая маршрутизация

```cpp
#include <fastdiam/core/decode.hpp>
#include <fastdiam/messages/3gpp/s6a/ula.hpp>
#include <fastdiam/messages/3gpp/s6a/ulr.hpp>

#include <cstddef>
#include <iostream>
#include <span>

using Registry = fastdiam::MessageRegistry<fastdiam::s6a::UpdateLocationRequest,
                                          fastdiam::s6a::UpdateLocationAnswer>;

void dispatch(std::span<const std::byte> wire)
{
    auto [message, error] = fastdiam::decode<Registry>(wire);
    if (error or not message)
    {
        return;
    }

    if (auto* request = message->as<fastdiam::s6a::UpdateLocationRequest>())
    {
        std::cout << request->originHost->view() << '\n';
    }
}
```

Реестр — compile-time таблица: в него включаются только нужные приложению типы. Ответ приходит как `BaseMessage`-указатель, поэтому для доступа к полям используется `as<T>()`.

## API

| Заголовок | Назначение |
| --- | --- |
| `<fastdiam/core/decode.hpp>` | `decodeMessage<MessageT>`, `decode<Registry>`, `decodeDiamHeader` |
| `<fastdiam/core/encode.hpp>` | `encodedSize`, `encode` |
| `<fastdiam/core/message.hpp>` | `Message<Data, ApplicationId, CommandCode, Kind, ...>`, `create`, `createWithApplicationId`, `createWithApplicationIdAndCommandCode` |
| `<fastdiam/core/avp.hpp>` | `Avp`, `Required`, `Optional`, `Repeated` и value-типы |
| `<fastdiam/core/bitMask.hpp>` | `BitMask<Enum>` и сгенерированные bitmask-enum |
| `<fastdiam/core/error.hpp>` | `ErrorPtr` и типизированные ошибки |
| `<fastdiam/core/header.hpp>`, `<fastdiam/core/wireTypes.hpp>` | Diameter header и wire value types |
| `<fastdiam/messages/...>` | сгенерированные типы сообщений; подробности по namespace — в соседнем `README.md` |

Основные операции: `decodeMessage<MessageT>(bytes[, source])` проверяет, что header соответствует `MessageT`; `decode<Registry>(bytes[, source])` выбирает message-тип по зарегистрированным ключам. Обе функции возвращают `{message, error}`. Опциональная `source` — `BlockSource` для переиспользуемого пула памяти. Сгенерированный `MessageT::create(...)` создаёт сообщение для encode; `encodedSize` и `encode` работают с предоставленным буфером.

Соглашения об именах: AVP-алиасы имеют суффикс `Avp` (`fastdiam::SessionIdAvp`), enum- и Grouped-типы — без суффикса (`fastdiam::SubscriptionData`); сообщение называется по полному имени команды в namespace интерфейса (`fastdiam::s6a::UpdateLocationRequest`), его Data-тип — `<CommandName>Data`.

## Поддерживаемые интерфейсы

Несколько namespace может соответствовать одному Application-ID: namespace задаёт семейство грамматик, а не reference point. Для каждого namespace есть README с полным списком сообщений, кодов и ограничений поддержки.

| Спецификация | Namespace (Application-ID) |
| --- | --- |
| RFC 6733 — Diameter Base Protocol | [common (0)](fastdiam/messages/ietf/common/README.md), [accounting (3)](fastdiam/messages/ietf/accounting/README.md), [any (any)](fastdiam/messages/ietf/any/README.md) |
| TS 29.061 — Gmb / SGmb | [gmb (16777223)](fastdiam/messages/3gpp/gmb/README.md), [sgmb (16777292)](fastdiam/messages/3gpp/sgmb/README.md) |
| TS 29.109 — Zh / Zn / Zpn | [zh (16777221)](fastdiam/messages/3gpp/zh/README.md), [zn (16777220)](fastdiam/messages/3gpp/zn/README.md), [zpn (16777268)](fastdiam/messages/3gpp/zpn/README.md) |
| TS 29.128 — T6a / T6b | [t6a (16777346)](fastdiam/messages/3gpp/t6a/README.md) |
| TS 29.153 — Ns | [ns (16777347)](fastdiam/messages/3gpp/ns/README.md) |
| TS 29.154 — Nt / Nta | [nt (16777348)](fastdiam/messages/3gpp/nt/README.md), [nta (16777358)](fastdiam/messages/3gpp/nta/README.md) |
| TS 29.172 — SLg | [slg (16777255)](fastdiam/messages/3gpp/slg/README.md) |
| TS 29.173 — SLh | [slh (16777291)](fastdiam/messages/3gpp/slh/README.md) |
| TS 29.212 — Gx / Gxx / Sd / S15 / St | [gx (16777238)](fastdiam/messages/3gpp/gx/README.md), [gxx (16777266)](fastdiam/messages/3gpp/gxx/README.md), [sd (16777303)](fastdiam/messages/3gpp/sd/README.md), [s15 (16777318)](fastdiam/messages/3gpp/s15/README.md), [st (16777349)](fastdiam/messages/3gpp/st/README.md) |
| TS 29.214 — Rx | [rx (16777236)](fastdiam/messages/3gpp/rx/README.md) |
| TS 29.215 — S9 / S9a / S9a* | [s9 (16777267)](fastdiam/messages/3gpp/s9/README.md), [s9a (16777319)](fastdiam/messages/3gpp/s9a/README.md), [s9astar (16777320)](fastdiam/messages/3gpp/s9astar/README.md) |
| TS 29.217 — Np | [np (16777342)](fastdiam/messages/3gpp/np/README.md) |
| TS 29.219 — Sy | [sy (16777302)](fastdiam/messages/3gpp/sy/README.md) |
| TS 29.229 — Cx / Dx | [cx (16777216)](fastdiam/messages/3gpp/cx/README.md) |
| TS 29.234 — Wx / Pr | [wx (16777219)](fastdiam/messages/3gpp/wx/README.md), [pr (16777230)](fastdiam/messages/3gpp/pr/README.md) |
| TS 29.272 — S6a / S6d / S7a / S7d / S13 | [s6a (16777251)](fastdiam/messages/3gpp/s6a/README.md), [s7a (16777308)](fastdiam/messages/3gpp/s7a/README.md), [s13 (16777252)](fastdiam/messages/3gpp/s13/README.md) |
| TS 29.273 — SWm / SWx / STa / S6b | [sta (16777250)](fastdiam/messages/3gpp/sta/README.md), [swm (16777264)](fastdiam/messages/3gpp/swm/README.md), [swx (16777265)](fastdiam/messages/3gpp/swx/README.md), [s6b (16777272)](fastdiam/messages/3gpp/s6b/README.md) |
| TS 29.283 — DDM | [ddm (16777351)](fastdiam/messages/3gpp/ddm/README.md) |
| TS 29.329 — Sh | [sh (16777217)](fastdiam/messages/3gpp/sh/README.md) |
| TS 29.330 — Sc | [sc (16777363)](fastdiam/messages/3gpp/sc/README.md) |
| TS 29.336 — S6m / S6n / S6t | [s6m (16777310)](fastdiam/messages/3gpp/s6m/README.md), [s6t (16777345)](fastdiam/messages/3gpp/s6t/README.md) |
| TS 29.337 — T4 | [t4 (16777311)](fastdiam/messages/3gpp/t4/README.md) |
| TS 29.338 — S6c / SGd | [s6c (16777312)](fastdiam/messages/3gpp/s6c/README.md), [sgd (16777313)](fastdiam/messages/3gpp/sgd/README.md) |
| TS 29.343 — PC2 | [pc2 (16777350)](fastdiam/messages/3gpp/pc2/README.md) |
| TS 29.344 — PC4a | [pc4a (16777336)](fastdiam/messages/3gpp/pc4a/README.md) |
| TS 29.345 — PC6 / PC7 | [pc6pc7 (16777340)](fastdiam/messages/3gpp/pc6pc7/README.md) |
| TS 29.368 — Tsp | [tsp (16777309)](fastdiam/messages/3gpp/tsp/README.md) |
| TS 29.388 — V4 | [v4 (16777355)](fastdiam/messages/3gpp/v4/README.md) |
| TS 29.389 — V6 | [v6 (16777356)](fastdiam/messages/3gpp/v6/README.md) |
| TS 29.468 — MB2-C | [mb2c (16777335)](fastdiam/messages/3gpp/mb2c/README.md) |
| TS 32.299 — Rf / Ro | [ro (4)](fastdiam/messages/3gpp/ro/README.md) |

Справочные `TS 29.228` и `TS 29.328` не задают собственных Diameter-сообщений; `TS 29.230` используется как реестр application-, command- и AVP-кодов при validation. Общие замечания о покрытии и ограничениях моделирования — в `docs/coverage-notes.md`.

## Бенчмарки

S6a ULR/ULA: полный decode или encode, один поток; значения — ns на операцию. Замер 2026-12-28 на Intel Core i5-12400 (WSL2 Ubuntu 20.04, g++ 10.5.0, Go 1.27.5, 20 000 итераций × 5 trials × 5 interleaved rounds). ULR — 180 B, ULA — 116 B; fastDiam использует `BlockAllocator<4096, 4096, 1024>`.

| Операция | fastDiam | go-diameter | openDiameter | Ускорение vs go | vs openDiameter |
| --- | ---: | ---: | ---: | ---: | ---: |
| decode ULR | 210.3 | 929.9 | 40 568.0 | 4.42× | 192.87× |
| decode ULA | 155.6 | 647.7 | 26 164.5 | 4.16× | 168.13× |
| encode ULR | 32.1 | 321.0 | 1 448.1 | 10.00× | 45.14× |
| encode ULA | 24.0 | 214.6 | 936.9 | 8.94× | 39.01× |

Это микробенчмарк одного среза S6a, а не RTT или пропускная способность сети. Методика, условия и дополнительные замеры — в `docs/benchmarks.md`. Исходные benchmark-скрипты и CSV лежат в локальном `benchmarks/` (каталог исключён из Git).

## Структура

```text
fastdiam/
├── core/                # Avp, Message, MessageRegistry, decode, encode, wire types
├── avps/
│   ├── common.hpp       # AVP, общие для нескольких семейств
│   ├── ietf/<interface>/
│   ├── 3gpp/<interface>/
│   └── etsi/<interface>/
└── messages/
    ├── ietf/<interface>/ # тонкие message-заголовки
    └── 3gpp/<interface>/ # README.md с поддержкой namespace
tests/
docs/benchmarks.md
```

Заголовки AVP разложены по области использования: `avps/common.hpp` — несколько семейств, `avps/<family>/common.hpp` — несколько интерфейсов семейства, `avps/<family>/<interface>/common.hpp` — несколько сообщений, `avps/<family>/<interface>/<message>.hpp` — одно сообщение. Message-заголовок тонкий: тип сообщения и alias, плюс включение своего per-message AVP-заголовка.

## Checks

Из корня code-репозитория:

```powershell
python runClangFormat.py
python runClangTidy.py --build-dir build
python runCppcheck.py --build-dir build
```

Из контейнера проекта (там, где лежит `generator/`):

```powershell
python generator/generate.py --check
python generator/generate.py --check --strict-registry
python -m unittest discover -s generator -p "test_*.py"
```

- `runClangFormat.py` проверяет только рукописные C++-файлы; generated-заголовки форматирует генератор.
- `clang-tidy` и `cppcheck` — дополнительные статические проверки; в текущем main есть их прежние замечания.
- `cpp_utils` подтягивается через FetchContent с закреплённым commit.
- Сгенерированные заголовки коммитятся, но вручную не редактируются; `--check` ловит расхождение с генератором.
- На Windows проверено с MSYS2 clang64: `D:msys64clang64in` в `PATH`, clang 23.1.8.
- OpenSpec-валидация проекта: `openspec validate --all --store fast-diam` (из контейнера проекта).

## Не-цели

- транспорт и фрейминг TCP/SCTP, установление соединений;
- хранение состояния сессий, Hop-by-Hop routing, детекция дублей;
- полноценный DRA/relay и политика сетевой маршрутизации;
- проверка бизнес-логики: согласованность Application-ID с Auth-/Acct-Application-ID и Vendor-Specific-Application-ID;
- учёт позиционного порядка AVP сверх CCF-полей: декодер принимает AVP в любом порядке, encoder сохраняет CCF-порядок.

## Ссылки

- [Генератор и reviewed-грамматики](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/README.md)
- [OpenSpec-спеки проекта](https://github.com/Wintari/yet-another-pet-projects/tree/main/projects/fast-diam/spec/openspec/specs)
- [Дорожная карта покрытия](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/spec/openspec/roadmap.md)
