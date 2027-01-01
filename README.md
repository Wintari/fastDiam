# fastDiam

C++20-библиотека для типизированной работы с Diameter. Сообщения, AVP, Grouped-структуры, enum и bitmask-типы построены по reviewed-грамматикам RFC 6733 и 3GPP. Декодер и энкодер header-only, без исключений и RTTI.

[Возможности](#возможности) · [Быстрый старт](#быстрый-старт) · [Примеры](#примеры) · [Поддерживаемые интерфейсы](#поддерживаемые-интерфейсы) · [Бенчмарки](#бенчмарки) · [Checks](#checks)

| | |
| --- | --- |
| Язык | C++20 |
| Поставка | header-only, CMake ≥ 3.26 |
| Состав | 668 заголовков: 1811 AVP, 420 Grouped, 298 message definitions |
| Грамматики | RFC 6733, RFC 4006 и 3GPP Rel-19 |
| Тесты | GoogleTest 1.18 + CTest |

## Возможности

- **Типизированная грамматика.** Сообщения, AVP, Grouped-, enum- и bitmask-значения — обычные C++ типы с метаданными кодов и флагов.
- **Безопасный разбор.** `decodeMessage<T>` проверяет Diameter header, кардинальность и флаги AVP и возвращает первую типизированную ошибку, не теряя уже разобранные поля.
- **Кодирование без скрытых аллокаций.** `encodedSize(message)` и `encode(message, output)` пишут в предоставленный буфер.
- **Arena-владение.** Результат декодирования владеет arena, в которой размещены строки, grouped-структуры и repeated-поля. Можно передать свой `BlockSource`.
- **Статическая маршрутизация.** `MessageRegistry<...>` и `decode<Registry>` выбирают тип по Application-ID, command code и kind; есть generic `fastdiam::any::ErrorAnswer` для `answer-message`.

## Быстрый старт

Нужны компилятор C++20 (проверено на clang 23.1.8), CMake ≥ 3.26 и Ninja.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Библиотека разделена на два CMake target’а:

- `fastdiam::codec` (реальный target `fastdiam-codec`) — обобщённый кодек: `Avp`, `Message`, decode/encode, ошибки, registry и wire-типы;
- `fastdiam::dictionary` (target `fastdiam-dictionary`) — сгенерированные типы сообщений и AVP; зависит от `fastdiam::codec` в одну сторону.

```cmake
add_subdirectory(path/to/fastdiam)
target_link_libraries(my_app PRIVATE fastdiam::codec fastdiam::dictionary)
```

Если используются только собственные структуры сообщений, достаточно `fastdiam::codec`. Umbrella-target нет: выбор библиотеки остаётся явным.

При первом configure CMake подтягивает закреплённый commit `yet-another-cpp-utils` через FetchContent. Для офлайн-сборки укажите `-DFETCHCONTENT_SOURCE_DIR_CPP_UTILS=<path>`. Тестовые цели подключаются при `BUILD_TESTING=ON` (см. `CMakeLists.txt`).

## Примеры

### Декодирование входящего сообщения

```cpp
#include <fastdiam/codec/decode.hpp>
#include <fastdiam/codec/error.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/ulr.hpp>

#include <cstddef>
#include <iostream>
#include <span>

void printOrigin(std::span<const std::byte> wire)
{
    auto [request, error] = fastdiam::decodeMessage<fastdiam::s6a::UpdateLocationRequest>(wire);

    if (error)
    {
        switch (error->getErrorCode())
        {
        case fastdiam::ErrorCode::UnknownMandatoryAvp:
            if (auto* unknown = error->as<fastdiam::UnknownMandatoryAvpError>())
            {
                const auto key = unknown->getAvp().getKey();
                std::cerr << "unknown mandatory AVP: " << key.getCode()
                          << ", vendor " << key.getVendor() << '\n';
            }
            break;
        case fastdiam::ErrorCode::MissingRequiredAvp:
            if (auto* missing = error->as<fastdiam::MissingRequiredAvpError>())
            {
                std::cerr << "missing AVP: " << missing->getMissing().getCode() << '\n';
            }
            break;
        default:
            std::cerr << "decode error: " << static_cast<int>(error->getErrorCode()) << '\n';
            break;
        }
        return;
    }

    std::cout << request->originHost->view() << '\n'
              << request->userName->view() << '\n';
}
```

`error` — типизированный `ErrorPtr`. `error->getErrorCode()` даёт `ErrorCode` для ветвления через `switch`; внутри нужного `case` вызов `error->as<...>()` сужает ошибку до класса с деталями (`getAvp()`, `getMissing()` и т. п.). При ошибке на уровне AVP сообщение может остаться частично заполненным.

### Кодирование ответа

```cpp
#include <fastdiam/codec/encode.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/ula.hpp>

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

    answer->sessionId        = session;
    answer->authSessionState = fastdiam::AuthSessionState::NoStateMaintained;
    answer->originHost       = "hss.example.com";
    answer->originRealm      = "example.com";
    answer->resultCode       = fastdiam::ResultCode::DiameterSuccess;

    std::vector<std::byte> wire(fastdiam::encodedSize(*answer));
    const auto written = fastdiam::encode(*answer, wire);
    assert(written == wire.size());
    return wire;
}
```

Строковые AVP принимают `std::string_view` напрямую: подходят `std::string`, `std::string_view`, строковые литералы и `char[]` — всё, что неявно приводится к `std::string_view`. `answer->sessionId = session`, `answer->originHost = "hss.example.com"`. `create` принимает hop-by-hop и end-to-end ID и возвращает `MessagePtr`; пустой указатель означает ошибку создания. `encode` возвращает число записанных байт; размер буфера должен быть не меньше `encodedSize(*answer)`.

### Статическая маршрутизация

```cpp
#include <fastdiam/codec/decode.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/air.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/ulr.hpp>

#include <cstddef>
#include <iostream>
#include <span>

using UpdateLocation    = fastdiam::s6a::UpdateLocationRequest;
using AuthenticationInfo = fastdiam::s6a::AuthenticationInformationRequest;

using Registry = fastdiam::MessageRegistry<UpdateLocation, AuthenticationInfo>;

void dispatch(std::span<const std::byte> wire)
{
    auto [message, error] = fastdiam::decode<Registry>(wire);
    if (error)
    {
        return;
    }

    if (auto* request = message->as<UpdateLocation>())
    {
        std::cout << "ULR from " << request->originHost->view() << '\n';
    }
    else if (auto* request = message->as<AuthenticationInfo>())
    {
        std::cout << "AIR from " << request->originHost->view() << '\n';
    }
}
```

`UpdateLocation` и `AuthenticationInfo` — message-типы из сгенерированных заголовков. `Registry` — compile-time таблица только нужных приложению типов; результат `decode<Registry>` приходит как `BaseMessage`-указатель, поэтому тип уточняется через `as<T>()`.


### Ручная диспетчеризация: Application-ID, command code и ErrorCode

Если нужен явный разбор вместо `as<T>()`, используйте `getApplicationId()`/`getCommandCode()` и публичные статические константы `MessageT::applicationId`/`MessageT::commandCode`. Для ошибок предусмотрен `switch (error->getErrorCode())`.

```cpp
#include <fastdiam/codec/decode.hpp>
#include <fastdiam/codec/error.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/air.hpp>
#include <fastdiam/dictionary/messages/3gpp/s6a/ulr.hpp>

#include <cstddef>
#include <iostream>
#include <span>

using UpdateLocation      = fastdiam::s6a::UpdateLocationRequest;
using AuthenticationInfo = fastdiam::s6a::AuthenticationInformationRequest;

using Registry = fastdiam::MessageRegistry<UpdateLocation, AuthenticationInfo>;

void route(std::span<const std::byte> wire)
{
    auto [message, error] = fastdiam::decode<Registry>(wire);
    if (error)
    {
        switch (error->getErrorCode())
        {
        case fastdiam::ErrorCode::MissingRequiredAvp:
            if (auto* e = error->as<fastdiam::MissingRequiredAvpError>())
            {
                std::cerr << "missing AVP " << e->getMissing().getCode() << '\n';
            }
            break;
        case fastdiam::ErrorCode::UnknownMandatoryAvp:
            if (auto* e = error->as<fastdiam::UnknownMandatoryAvpError>())
            {
                std::cerr << "unknown AVP " << e->getAvp().getKey().getCode() << '\n';
            }
            break;
        default:
            std::cerr << "error " << static_cast<int>(error->getErrorCode()) << '\n';
            break;
        }
        return;
    }

    switch (message->getApplicationId())
    {
    case UpdateLocation::applicationId:
        switch (message->getCommandCode())
        {
        case UpdateLocation::commandCode:
            if (auto* request = message->as<UpdateLocation>())
            {
                std::cout << "ULR from " << request->originHost->view() << '\n';
            }
            return;
        case AuthenticationInfo::commandCode:
            if (auto* request = message->as<AuthenticationInfo>())
            {
                std::cout << "AIR from " << request->originHost->view() << '\n';
            }
            return;
        default:
            return;
        }
    default:
        return;
    }
}
```

`getApplicationId()` и `getCommandCode()` — значения из Diameter header; `applicationId`/`commandCode` у message-типа — их статические аналоги для `switch`. Конкретный тип ошибки после `switch` сужается обычным `as<...>()`.

## API

| Заголовок | Назначение |
| --- | --- |
| `<fastdiam/codec/decode.hpp>` | `decodeMessage<MessageT>`, `decode<Registry>`, `decodeDiamHeader` |
| `<fastdiam/codec/encode.hpp>` | `encodedSize`, `encode` |
| `<fastdiam/codec/message.hpp>` | `Message<Data, ApplicationId, CommandCode, Kind, ...>`, `create`, `createWithApplicationId`, `createWithApplicationIdAndCommandCode` |
| `<fastdiam/codec/avp.hpp>` | `Avp`, `Required`, `Optional`, `Repeated` и value-типы |
| `<fastdiam/codec/bitMask.hpp>` | `BitMask<Enum>` и сгенерированные bitmask-enum |
| `<fastdiam/codec/error.hpp>` | `ErrorPtr` и типизированные ошибки |
| `<fastdiam/codec/header.hpp>`, `<fastdiam/codec/wireTypes.hpp>` | Diameter header и wire value types |
| `<fastdiam/dictionary/messages/...>` | типы сообщений; подробности по namespace — в соседнем `README.md` |

Основные операции: `decodeMessage<MessageT>(bytes[, source])` проверяет, что header соответствует `MessageT`; `decode<Registry>(bytes[, source])` выбирает message-тип по зарегистрированным ключам. Обе функции возвращают `{message, error}`. Опциональная `source` — `BlockSource` для переиспользуемого пула памяти. Сгенерированный `MessageT::create(...)` создаёт сообщение для encode; `encodedSize` и `encode` работают с предоставленным буфером.

Соглашения об именах: AVP-алиасы имеют суффикс `Avp` (`fastdiam::SessionIdAvp`), enum- и Grouped-типы — без суффикса (`fastdiam::SubscriptionData`); сообщение называется по полному имени команды в namespace интерфейса (`fastdiam::s6a::UpdateLocationRequest`), его Data-тип — `<CommandName>Data`.

## Поддерживаемые интерфейсы

Несколько namespace может соответствовать одному Application-ID: namespace задаёт семейство грамматик, а не reference point. Для каждого namespace есть README с полным списком сообщений, кодов и ограничений поддержки.

| Спецификация | Namespace (Application-ID) |
| --- | --- |
| RFC 6733 — Diameter Base Protocol | [common (0)](fastdiam/dictionary/messages/ietf/common/README.md), [accounting (3)](fastdiam/dictionary/messages/ietf/accounting/README.md), [any (any)](fastdiam/dictionary/messages/ietf/any/README.md) |
| TS 29.061 — Gmb / SGmb | [gmb (16777223)](fastdiam/dictionary/messages/3gpp/gmb/README.md), [sgmb (16777292)](fastdiam/dictionary/messages/3gpp/sgmb/README.md) |
| TS 29.109 — Zh / Zn / Zpn | [zh (16777221)](fastdiam/dictionary/messages/3gpp/zh/README.md), [zn (16777220)](fastdiam/dictionary/messages/3gpp/zn/README.md), [zpn (16777268)](fastdiam/dictionary/messages/3gpp/zpn/README.md) |
| TS 29.128 — T6a / T6b | [t6a (16777346)](fastdiam/dictionary/messages/3gpp/t6a/README.md) |
| TS 29.153 — Ns | [ns (16777347)](fastdiam/dictionary/messages/3gpp/ns/README.md) |
| TS 29.154 — Nt / Nta | [nt (16777348)](fastdiam/dictionary/messages/3gpp/nt/README.md), [nta (16777358)](fastdiam/dictionary/messages/3gpp/nta/README.md) |
| TS 29.172 — SLg | [slg (16777255)](fastdiam/dictionary/messages/3gpp/slg/README.md) |
| TS 29.173 — SLh | [slh (16777291)](fastdiam/dictionary/messages/3gpp/slh/README.md) |
| TS 29.212 — Gx / Gxx / Sd / S15 / St | [gx (16777238)](fastdiam/dictionary/messages/3gpp/gx/README.md), [gxx (16777266)](fastdiam/dictionary/messages/3gpp/gxx/README.md), [sd (16777303)](fastdiam/dictionary/messages/3gpp/sd/README.md), [s15 (16777318)](fastdiam/dictionary/messages/3gpp/s15/README.md), [st (16777349)](fastdiam/dictionary/messages/3gpp/st/README.md) |
| TS 29.214 — Rx | [rx (16777236)](fastdiam/dictionary/messages/3gpp/rx/README.md) |
| TS 29.215 — S9 / S9a / S9a* | [s9 (16777267)](fastdiam/dictionary/messages/3gpp/s9/README.md), [s9a (16777319)](fastdiam/dictionary/messages/3gpp/s9a/README.md), [s9astar (16777320)](fastdiam/dictionary/messages/3gpp/s9astar/README.md) |
| TS 29.217 — Np | [np (16777342)](fastdiam/dictionary/messages/3gpp/np/README.md) |
| TS 29.219 — Sy | [sy (16777302)](fastdiam/dictionary/messages/3gpp/sy/README.md) |
| TS 29.229 — Cx / Dx | [cx (16777216)](fastdiam/dictionary/messages/3gpp/cx/README.md) |
| TS 29.234 — Wx / Pr | [wx (16777219)](fastdiam/dictionary/messages/3gpp/wx/README.md), [pr (16777230)](fastdiam/dictionary/messages/3gpp/pr/README.md) |
| TS 29.272 — S6a / S6d / S7a / S7d / S13 | [s6a (16777251)](fastdiam/dictionary/messages/3gpp/s6a/README.md), [s7a (16777308)](fastdiam/dictionary/messages/3gpp/s7a/README.md), [s13 (16777252)](fastdiam/dictionary/messages/3gpp/s13/README.md) |
| TS 29.273 — SWm / SWx / STa / S6b | [sta (16777250)](fastdiam/dictionary/messages/3gpp/sta/README.md), [swm (16777264)](fastdiam/dictionary/messages/3gpp/swm/README.md), [swx (16777265)](fastdiam/dictionary/messages/3gpp/swx/README.md), [s6b (16777272)](fastdiam/dictionary/messages/3gpp/s6b/README.md) |
| TS 29.283 — DDM | [ddm (16777351)](fastdiam/dictionary/messages/3gpp/ddm/README.md) |
| TS 29.329 — Sh | [sh (16777217)](fastdiam/dictionary/messages/3gpp/sh/README.md) |
| TS 29.330 — Sc | [sc (16777363)](fastdiam/dictionary/messages/3gpp/sc/README.md) |
| TS 29.336 — S6m / S6n / S6t | [s6m (16777310)](fastdiam/dictionary/messages/3gpp/s6m/README.md), [s6t (16777345)](fastdiam/dictionary/messages/3gpp/s6t/README.md) |
| TS 29.337 — T4 | [t4 (16777311)](fastdiam/dictionary/messages/3gpp/t4/README.md) |
| TS 29.338 — S6c / SGd | [s6c (16777312)](fastdiam/dictionary/messages/3gpp/s6c/README.md), [sgd (16777313)](fastdiam/dictionary/messages/3gpp/sgd/README.md) |
| TS 29.343 — PC2 | [pc2 (16777350)](fastdiam/dictionary/messages/3gpp/pc2/README.md) |
| TS 29.344 — PC4a | [pc4a (16777336)](fastdiam/dictionary/messages/3gpp/pc4a/README.md) |
| TS 29.345 — PC6 / PC7 | [pc6pc7 (16777340)](fastdiam/dictionary/messages/3gpp/pc6pc7/README.md) |
| TS 29.368 — Tsp | [tsp (16777309)](fastdiam/dictionary/messages/3gpp/tsp/README.md) |
| TS 29.388 — V4 | [v4 (16777355)](fastdiam/dictionary/messages/3gpp/v4/README.md) |
| TS 29.389 — V6 | [v6 (16777356)](fastdiam/dictionary/messages/3gpp/v6/README.md) |
| TS 29.468 — MB2-C | [mb2c (16777335)](fastdiam/dictionary/messages/3gpp/mb2c/README.md) |
| TS 32.299 — Rf / Ro | [ro (4)](fastdiam/dictionary/messages/3gpp/ro/README.md) |

Справочные `TS 29.228` и `TS 29.328` не задают собственных Diameter-сообщений; `TS 29.230` используется как реестр application-, command- и AVP-кодов при проверке. Общие замечания о покрытии и ограничениях моделирования — в `docs/coverage-notes.md`.

## Бенчмарки

Замер 2026-12-31: Intel Core i5-12400, WSL2 Ubuntu 20.04, g++ 10.5.0, один поток. Значения — ns/операция, медиана пяти независимых запусков. `decode cold` — после `_mm_clflush` cache lines входного wire (TLB не вытесняется); `encode cold*` — после CLFLUSH выходного буфера.

`AVP top / total` — число AVP верхнего уровня и с учётом вложенных.

| Shape | Bytes | AVP top / total | decode warm | decode cold | encode warm | encode cold* |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| CLA | 176 | 5 / 5 | 111.0 | 173.5 | 21.0 | 22.8 |
| ULA_S | 220 | 6 / 8 | 184.3 | 245.2 | 158.6 | 141.0 |
| ULR_S | 364 | 10 / 12 | 190.0 | 244.4 | 52.2 | 50.9 |
| ULR_L | 1808 | 38 / 48 | 630.1 | 762.0 | 160.1 | 243.6 |
| ULA_L | 2164 | 10 / 133 | 1698.7 | 1780.0 | 557.8 | 620.2 |

На тех же ULR/ULA-фикстурах fastDiam (warm) быстрее go-diameter v4.26.0 (Go 1.27.5) в 7.7–16.2× на decode и 2.3–16.4× на encode. Полная сравнительная таблица, оговорки и методика — в `docs/benchmarks.md`. `*` encode cold отражает CLFLUSH только выходного буфера и близок к warm.

## Структура

```text
fastdiam/
├── codec/               # Avp, Message, MessageRegistry, decode, encode, wire types
└── dictionary/
    ├── avps/             # сгенерированные AVP-каталоги
    │   ├── common.hpp    # AVP, общие для нескольких семейств
    │   ├── ietf/<interface>/
    │   ├── 3gpp/<interface>/
    │   └── etsi/<interface>/
    └── messages/
        ├── ietf/<interface>/ # тонкие message-заголовки
        └── 3gpp/<interface>/ # README.md с поддержкой namespace
tests/
docs/benchmarks.md
```

Заголовки AVP разложены по области использования: `fastdiam/dictionary/avps/common.hpp` — несколько семейств, `fastdiam/dictionary/avps/<family>/common.hpp` — несколько интерфейсов семейства, `fastdiam/dictionary/avps/<family>/<interface>/common.hpp` — несколько сообщений, `fastdiam/dictionary/avps/<family>/<interface>/<message>.hpp` — одно сообщение. Message-заголовок тонкий: тип сообщения и alias, плюс включение своего per-message AVP-заголовка.

## Checks

Из корня репозитория:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
python runClangFormat.py
```

Дополнительно доступны `runClangTidy.py --build-dir build` и `runCppcheck.py --build-dir build` (нужен `compile_commands.json`, см. быстрый старт). `cpp_utils` подтягивается через FetchContent с закреплённым commit. Сборка проверялась на Windows (MSYS2 clang64) с clang 23.1.8.

## Ссылки

- [OpenSpec-спеки проекта](https://github.com/Wintari/yet-another-pet-projects/tree/main/projects/fast-diam/spec/openspec/specs)
- [Дорожная карта покрытия](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/spec/openspec/roadmap.md)
