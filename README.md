# fastDiam

Типобезопасный C++20-кодек протокола Diameter: сгенерированные сообщения и AVP из reviewed-грамматик RFC 6733 и 3GPP, детерминированные decode/encode без исключений и RTTI.

| | |
| --- | --- |
| Язык | C++20 |
| Сборка | CMake ≥ 3.26 + Ninja |
| Генератор | Python ≥ 3.11, находится в контейнере проекта: `../generator/` |
| Покрытие | RFC 6733, TS 29.272, TS 29.273, TS 29.228/29.229, TS 29.328/29.329, TS 29.336, TS 29.338, TS 29.173, TS 29.109, TS 29.234 (Wx/Pr), TS 29.344 (PC4a), TS 29.388 (V4), TS 29.330 (Sc), TS 29.128 (T6a/T6b), TS 29.368 (Tsp), TS 29.337 (T4), TS 29.153 (Ns), TS 29.154 (Nt/Nta), TS 29.343 (PC2), TS 29.389 (V6), TS 29.468 (MB2-C), TS 29.283 (DDM), TS 29.212 (Gx/Gxx/Sd/S15/St), TS 29.214 (Rx), TS 29.215 (S9/S9a), TS 29.217 (Np), TS 29.219 (Sy), TS 32.299 (Rf/Ro) |
| Сгенерировано | 668 заголовков (48 reviewed source-файлов, 1811 AVP, 298 message definitions, 1 ErrorAnswer, 420 Grouped) |
| Тесты | GoogleTest 1.18, запуск через CTest |

## Возможности

- Типизированные сообщения, AVP и Grouped-структуры, сгенерированные из reviewed CCF и AVP-каталогов.
- Битовые маски сообщений (`SIR-Flags`, `UAR-Flags` и др.) — сгенерированные `enum class` битов и `BitMask<Enum>` с `get/set`, `value/set(uint32_t)`.
- Декодер/энкодер с явным владением памятью (arena allocator).
- `MessageRegistry` для статической маршрутизации по `(Application-ID, command code, kind)`.
- PXY metadata в типе сообщения и проверка P-бита: `proxiableAllowed` следует из CCF; отказ при P=1 там, где PXY не предусмотрен.
- RFC 6733 §7.2 generic error answer: общий `fastdiam::any::ErrorAnswerData` и один generic `fastdiam::any::ErrorAnswer` (`AnyApplicationId`, любой command code, E=1, `ProxiablePolicy::Allowed`).
- V-бит AVP проверяется по vendor: V=1 с Vendor-ID 0 отклоняется; encoder выводит V из vendor.
- Ошибки разбора — типизированный `Error`; `decodeMessage`/`decode<Registry>` возвращают `std::pair{message, error}` (на успехе `error == nullptr`). Сборка с `-fno-exceptions -fno-rtti`.
- Воспроизводимый генератор с `--check` и `--strict-registry`.

## Покрытие

| Спецификация | Область | Namespace / Application-ID |
| --- | --- | --- |
| RFC 6733 | Diameter Base Protocol | `common` (0), `accounting` (3), `any` (AnyApplicationId); Relay зарезервирован (сообщений нет) |
| TS 29.272 | S6a/S6d, S7a/S7d, S13/S13′ | `s6a` (16777251), `s7a` (16777308), `s13` (16777252) |
| TS 29.273 | SWa/SWa′, STa, SWd/SWd′, SWm, SWx, S6b | `sta` (16777250), `swm` (16777264), `swx` (16777265), `s6b` (16777272) |
| TS 29.229 | Cx/Dx protocol details | `cx` (16777216) |
| TS 29.329 | Sh protocol details | `sh` (16777217) |
| TS 29.328 | Sh/Dh/Ph flows and IE contents | reference-only: собственных Diameter-грамматических определений нет |
| TS 29.336 | S6m/S6n/S6t protocol details | `s6m` (16777310; S6n делит app-ID с S6m), `s6t` (16777345) |
| TS 29.338 | S6c/SGd protocol details | `s6c` (16777312), `sgd` (16777313; Gdd делит app-ID с SGd) |
| TS 29.173 | SLh protocol details | `slh` (16777291) |
| TS 29.109 | Zh/Zn/Zpn protocol details | `zh` (16777221), `zn` (16777220), `zpn` (16777268) |
| TS 29.234 | Wx/Pr protocol details (V11.2.0 — последняя доступная версия) | `wx` (16777219), `pr` (16777230); Wa/Wd/Wm/Wg вне scope |
| TS 29.344 | PC4a protocol details | `pc4a` (16777336) |
| TS 29.388 | V4 protocol details | `v4` (16777355) |
| TS 29.330 | Sc interface (IMS) | `sc` (16777363) |
| TS 29.128 | T6a/T6b protocol details | `t6a` (16777346; один app-ID для T6a и T6b) |
| TS 29.368 | Tsp protocol details | `tsp` (16777309) |
| TS 29.337 | T4 protocol details | `t4` (16777311) |
| TS 29.153 | Ns protocol details | `ns` (16777347) |
| TS 29.154 | Nt/Nta protocol details | `nt` (16777348), `nta` (16777358) |
| TS 29.343 | PC2 protocol details | `pc2` (16777350; legacy Rel-12 `16777337` не привязан) |
| TS 29.389 | V6 protocol details | `v6` (16777356) |
| TS 29.468 | MB2-C protocol details | `mb2c` (16777335) |
| TS 29.283 | Diameter Data Management protocol details | `ddm` (16777351) |
| TS 29.212 | Gx/Gxx/Sd/S15/St protocol details | `gx` (16777238), `gxx` (16777266), `sd` (16777303), `st` (16777349), `s15` (16777318) |
| TS 29.214 | Rx protocol details | `rx` (16777236) |
| TS 29.215 | S9/S9a protocol details | `s9` (16777267), `s9a` (16777319), `s9astar` (16777320) |
| TS 29.217 | Np protocol details | `np` (16777342) |
| TS 29.219 | Sy protocol details | `sy` (16777302) |
| TS 29.228 | Cx/Dx flows and IE contents | reference-only: собственных Diameter-грамматических определений нет |
| TS 29.230 | Application-/command-/AVP-code registry | только validation |

Namespace соответствует Application-ID, а не reference point. Например, `sta` покрывает SWa/SWa′, STa и SWd/SWd′: у них общий Application-ID 16777250.

## Структура

```text
fastdiam/
├── core/                         # Avp, Message, MessageRegistry, decode, encode, wire types
├── avps/
│   ├── common.hpp                # base: AVP, используемые несколькими семействами
│   ├── 3gpp/common.hpp           # 3GPP domain common
│   ├── ietf/common.hpp           # IETF domain common
│   ├── etsi/common.hpp           # ETSI domain common
│   ├── ietf/<interface>/
│   │   ├── common.hpp            # application common
│   │   └── <message>.hpp         # per-message AVP definitions / composer
│   ├── 3gpp/<interface>/...
│   └── etsi/<interface>/...
└── messages/
    ├── ietf/<interface>/*.hpp    # тонкие message-заголовки
    └── 3gpp/<interface>/*.hpp
```

- AVP-заголовки разложены по области использования, а не по TS: `avps/common.hpp` — несколько семейств, `avps/<family>/common.hpp` — несколько interface одного семейства, `avps/<family>/<interface>/common.hpp` — несколько сообщений одного interface, `avps/<family>/<interface>/<message>.hpp` — только одно сообщение.
- AVP, не достижимый ни из одного message, даёт warning генератору и не генерируется.
- Per-message AVP-заголовок генерируется всегда; если локальных AVP нет, он служит компоновщиком и включает app-common.
- Message-заголовок тонкий: содержит только message Data и alias, включает `fastdiam/core/message.hpp` и свой per-message AVP-заголовок.
- Один message-заголовок на команду: `messages/3gpp/s6a/ulr.hpp` соответствует команде `UpdateLocationRequest`.
- Имена файлов короткие, а публичные типы — полные: `fastdiam::s6a::UpdateLocationRequest`.

## Соглашения об именах

- AVP alias — суффикс `Avp`: `fastdiam::SessionIdAvp`, `fastdiam::SubscriptionDataAvp`.
- Enum и Grouped Data — без суффикса: `fastdiam::AuthSessionState`, `fastdiam::SubscriptionData`.
- Message alias — полное имя команды в namespace приложения: `fastdiam::s6a::UpdateLocationRequest`.
- Message Data — `<FullName>Data` в том же namespace: `fastdiam::s6a::UpdateLocationRequestData`.
- Generic error answer — единый `fastdiam::any::ErrorAnswer` в `fastdiam/messages/ietf/any/errorAnswer.hpp`; и `ErrorAnswerData` объявлен в том же заголовке `fastdiam/messages/ietf/any/errorAnswer.hpp`. Wildcard-маршрут по `MessageType::Error` находит его для любого app-id/command-code.
- Коллизия имён Cx/Sh: TS 29.329 `User-Data` 702 генерируется как `ShUserDataAvp` (в registry у записи 702 указан alias `Sh-User-Data`); Cx `UserDataAvp` 606 не меняется.
- TS 29.336: `S6n` не имеет отдельного app-ID и namespace — используется `s6m`. `User-Identifier` 3102 — union опциональных полей двух определений (S6m/S6n и S6t), shared AVP code.
- TS 29.173: `Serving-Node` и `Additional-Serving-Node` объединяют optional-поля TS29.336 и TS29.173; `LCS-Capabilities-Sets` остаётся raw `Unsigned32` (его биты делегированы TS 29.002).
- TS 29.109: Zpn CCF placeholder-коды разрешены по §6.0/§6.1 и TS29.230 (command 312, app 16777268); BIA CCF опечатка исправлена на `Bootstrapping-Info-Answer`; registry 402 alias: `NAF-Id` ← `NAF-Hostname`.
- TS 29.344 V18.1.0: 10 messages, 8 AVP, 3 Grouped, 4 bitmask catalogs; flags 3708 приняты provisional MV (в TS29.344 отсутствуют); per-app M-bit overrides для 5 reused AVP пока не выражаются — отмечено как ограничение.
- TS 29.388 V18.1.0: 8 messages в namespace `v4`, 5 V4 AVP, 2 Grouped; `V2X-Subscription-Data` расширен optional `V2X-PC5-Allowed-PLMN` как union с TS 29.272; 2 flag-каталога / 6 bits и 1 enum (PC5-RAT-Type).
- TS 29.330 V18.1.0: 4 сообщения (UDR/UDA, PUR/PUA), новых AVP нет; `Sh-User-Data` (702) используется вместо `User-Data` (606).
- TS 29.128 V19.2.0: 10 сообщений (CIR/CIA, RIR/RIA, CMR/CMA, ODR/ODA, TDR/TDA) в namespace `t6a`; 37 собственных AVP, 9 Grouped-форматов, 4 named Unsigned32 enum-каталога и 2 flag-каталога (CMR-Flags, TDA-Flags). Monitoring-Event-Configuration/Report расширены T6a/T6b-полями как union с TS 29.336; Terminal-Information не менялся. APN-Rate-Control-Status восстановлен из TS 29.274 Figure 8.38-10; `OctetSstring`→`OctetString`, `** Proxy-Info`→`*[ Proxy-Info ]`, `Number-of-UE-*` приведены к TS 29.230; feature bits MONTE/NIDD/Filtering/Extended Reference IDs описаны, но не добавлены глобальным flags-каталогом (Feature-List разделяется всеми приложениями).
- TS 29.368 V19.0.0: 4 сообщения (DAR/DAA, DNR/DNA) в namespace `tsp`; 12 Tsp AVP (3 Grouped, 4 Enumerated; `Priority-Indication` и `Application-Port-Identifier` общие с TS 29.336), 3 enum-каталога и flag-каталог `Feature-Supported-In-Final-Target`. `External-Id` из 29.368 трактуется как существующий `External-Identifier` (3111); `MTC-Error-Diagnostic` и `Validity-Time` добавлены минимальными зависимостями (TS 29.337 / RFC 4006).
- TS 29.337 V19.0.0: 4 сообщения (DTR/DTA, DRR/DRA) в namespace `t4`; 4 собственных AVP, 4 enum-каталога (SM-Delivery-Outcome-T4, Absent-Subscriber-Diagnostic-T4, Trigger-Action, MTC-Error-Diagnostic); Serving-Node/Additional-Serving-Node расширены шестью SMSF-полями как union с TS 29.336. `Old-Rference-Number`→`Old-Reference-Number`, `SMS-Application-Port-ID`→`Application-Port-Identifier`; DRMP M-bit override и feature bit остаются зафиксированными ограничениями.
- TS 29.153 V19.0.0: 4 сообщения (NSR/NSA, NCR/NCA) в namespace `ns`; 2 Ns AVP (Grouped Network-Congestion-Area-Report и named Unsigned32 Ns-Request-Type с 2 значениями), feature bits в V19.0.0 нет. Минимальные зависимости: TS 29.217 (Congestion-Level-Range/Value) и TS 29.154 (Network-Area-Info-List).
- TS 29.154 V19.0.0: 2 Nt-сообщения (BTR/BTA, namespace `nt`, app-id 16777348) и 4 Nta-сообщения (ECR/ECA, ERR/ERA, namespace `nta`, app-id 16777358); 16 AVP, 6 Grouped, enum Transfer-Request-Type и два bitmask-каталога (Event-Configuration-State, Event-Reporting-Results). Reused AVP добавлены minimal dependency-фрагментами; External-Group-Identifier→External-Identifier, Number-of-UEs разделён с TS 29.336; для Application-Service-Provider-Identity registry исправлен на UTF8String по TS 29.214.
- TS 29.343 V19.0.0: 4 сообщения (PXR/PXA, XAR/XAA) в namespace `pc2` (app-id 16777350; legacy 16777337 не привязан); 13 AVP, 3 Grouped, 2 enum-каталога (ProSe-Request-Type 0..13, Metadata-Indicator 0..2). Зависимости TS 29.345 добавлены фрагментом; оба suffix-range AVP смоделированы Grouped по подробной секции (таблица/registry говорят OctetString), именованный конфликт Application→App урегулирован.
- TS 29.389 V19.0.0: 2 сообщения PAR/PAA в namespace `v6` (app-id 16777356); 3 AVP, 2 Grouped, flag-каталог `V2X-Permission-in-VPLMN` (bits 0–1). Dependency `Application-Server` (836) добавлен из TS 32.299. Per-application M-bit overrides (OC-*/DRMP/Load/PC5-RAT-Type) не выражаются глобальной моделью.
- TS 29.468 V19.0.0: 4 сообщения (GAR/GAA, GNR/GNA) в namespace `mb2c` (app-id 16777335); 34 AVP, 12 Grouped, 6 flag-каталогов (43 bits), 2 enum-каталога; 6 feature bits (Heartbeat, MBMS Cell List, V2X Localized User Plane, FEC, ROHC, IPv4v6) — per-application Feature-List, не глобальный flags-каталог. Reused из TS29.061/29.212/29.214; MBMS-Session-Duration исправлен на OctetString, ROHC-Request/Userplane-Protocol-Result code 3526/3529.
- TS 29.283 V19.0.0: 6 сообщений (DPR/DPA, DUR/DUA, NDR/NDA) в namespace `ddm` (app-id 16777351); 16 DDM AVP (Sequence-Number уже из TS29.329), 3 Grouped, 4 непустых flag-каталога (6 bits) и 3 явно пустых (DUA/NDR/NDA-Flags, в релизе нет битов); registry 4513–4515 исправлен на Data/MCVideo-ID/MCData-ID.
- TS 29.212 V19.1.0: 24 сообщения (Gx/Gxx 4+4, Sd 6, St 6, S15 4) в namespace gx/gxx/sd/st/s15; 148 AVP, 38 Grouped, 39 enum-каталогов (163 значения) и 3 flag-каталога (10 bits). Добавлены зависимости TS29.214/32.299/29.061/RFC4006/8506/ETSI/3GPP2; часть dependency-групп RFC4006 оформлена wildcard-placeholder, dependency-enums — open без полного списка значений.
- TS 29.214 V19.3.0: 8 сообщений (AAR/AAA, RAR/RAA, STR/STA, ASR/ASA) в namespace `rx` (app-id 16777236); 82 AVP, 11 Grouped, 15 enum-каталогов (72 значения), 3 flag-каталога (7 bits). Добавлены зависимости TS29.212/29.061/TS32.299/RFC4006/ETSI; `Reservation-Priority` и `TWAN-Identifier`.
- TS 29.215 V19.0.0: 16 сообщений (S9 6, S9a 6, S9a* 4) в namespace s9/s9a/s9astar; 9 AVP, 2 Grouped, 4 enum-каталога (7 значений). Попутно исправлено обрезание CCF-полей с квантификаторами в TS29.212/29.214 и добавлены пропущенные Routing-Rule-Install (1081) и 3GPP-Selection-Mode (12).
- TS 29.217 V19.0.0: 6 сообщений (NRR/NRA, ARR/ARA, MUR/MUA) в namespace `np` (app-id 16777342); 14 AVP, 4 Grouped, 2 flag-каталога (33 bits).
- TS 29.219 V19.0.0: 6 сообщений (SLR/SLA, SNR/SNA, STR/STA) в namespace `sy` (app-id 16777302); 7 AVP, 2 Grouped, 1 enum (2 значения), 1 flag-каталог (2 bits); registry-тип Policy-Counter-Identifier исправлен на UTF8String.
- TS 29.002 V19.1.0 (dependency-only): flag-каталог `LCS-Capabilities-Sets` (AVP 2404, TS29.173) — bits 0–4: LCS Release 98/99, Release 4, 5, 6 и 7+.
- TS 29.234 V11.2.0: покрыты только Wx/Pr; RTR/RTA добавлены по exact-copy Cx §6.4.4 с исключением Public-Identity; недостающие RFC4005 prerequisites добавлены в rfc4005.md; `Charging-Characteristics` приведён к Integer32.
- RFC 6733: `Inband-Security-Id` имеет MUST M; `Proxy-Info` CCF содержит `*[ AVP ]`; source citations первых 18 AVP и 3 групп исправлены. V-бит с Vendor-ID 0 отклоняется; P-бит проверяется по PXY metadata.
- RFC 6733 §7.2: generic `answer-message` генерируется как один `fastdiam::any::ErrorAnswer`; пользователь добавляет его в MessageRegistry один раз, а decode находит по E-flag через wildcard-маршрут по app-id и command-code.
- Толерантный разбор: неизвестный mandatory AVP сохраняется как первая `UnknownMandatoryAvpError`, но разбор продолжается до конца; известные поля до/после доступны при ошибке. Сохраняется только первая ошибка, последующие игнорируются. Wildcard `*[ AVP ]` не создаёт typed-полей в Data; неизвестный optional по-прежнему игнорируется/wildcard. Любая AVP-ошибка сохраняется первой и разбор продолжается, пока граница следующего AVP известна; невалидный framing останавливает только текущий уровень.
- `Failed-AVP` (279) и `QoS-Parameters` (576) — wildcard-only AVP: их payload моделируется как raw `OctetString` (`view()` → span), а не как Grouped Data-структура. На wire они остаются Grouped TLV. `FailedAvpAvp::ValueType` и `QosParametersAvp::ValueType` равны `OctetString`.
- TS 29.061 V19.1.0: 14 сообщений (Gmb — 8 в namespace `gmb`, app-id 16777223; SGmb — 6 в `sgmb`, app-id 16777292), 48 AVP, 9 enum-каталогов (19 значений), 2 flag-каталога (3 bits). SGmb-варианты AVP 924/925 локально переименованы в `SGmb-MBMS-GW-SSM-IP-Address` / `SGmb-MBMS-GW-SSM-IPv6-Address` из-за коллизии имён с TS29.468 (коды и тип OctetString сохранены; alias в TS29.230 registry). Scope — только Gmb/SGmb, без Gi/Sgi и RADIUS.
- TS 29.172 V19.0.0: 4 сообщения (PLR/PLA, LRR/LRA) в namespace `slg` (app-id 16777255); 67 SLg AVP, 18 Grouped, 14 enum-каталогов (55 значений; включая named-Uint32 Area-Type и открытый SLg-Termination-Cause), 7 flag-каталогов (31 bit), плюс 5 reused LCS-AVP из TS32.299. Применён ренейм SLg-Termination-Cause (2548) из-за коллизии с RFC6733; `Area-Identification` исправлен на OctetString; в LRR добавлен пропущенный в CCF AMF-Instance-Id по §6.3.2.
- TS 29.329 V19.1.0: обновлена существующая Sh (8 сообщений, 23 AVP, 3 Grouped, 10 enum-каталогов / 45 значений, 1 flag-каталог / 2 bits): `Data-Reference` дополнен `ASRegistrationInfo (36)`. Sh-ee (§8: 4 сообщения, 25 AVP, 7 enum, 7 Grouped) **сознательно не реализован** по решению пользователя.
- TS 29.345 V19.0.0: 16 сообщений в namespace `pc6pc7` (app-id 16777340); 68 AVP, 20 Grouped, 5 enum-каталогов (18 значений), 3 flag-каталога (3 bits). По решению пользователя исключены undefined-поля ProSe-Query-Code/ProSe-Response-Code из Discovery-Auth-Request/Response (3 restricted Model B Discovery-Type помечены неподдерживаемыми; PDR/PDA остаются). Исправлены типы по §6.3 (WLAN-Link-Layer-Id, suffix-ranges → Grouped; ProSe-App-Code/App-Mask → OctetString); локальные имена PC6PC7-MAC-Address/PC6PC7-Time-Window с registry alias.
- TS 32.299 V19.0.0: Rf/Ro charging: 6 CCF — ACR/ACA (271) расширены полями Service-Context-Id, Service-Information и Experimental-Result в существующих RFC 6733 блоках; CCR/CCA (272) и RAR/RAA (258) добавлены как app-id 4 в namespace `ro`; 472 AVP (101 Grouped), 103 enum-каталога. По решению пользователя исключены undefined-поля Network-Element, Submission-Timestamp, Monitored-HPLMN-Identifier и конфликтующий M2M-Information; RAN-Start/End-Time переименованы в RAN-Start/End-Timestamp, 10 ссылок приведены к именам TS32.299, а `Filter-Id` коллизии TS29.345 локально назван PC6PC7-Filter-Id. `Message-Type`/`Message-Class` получили локальные `Charging-*` имена из-за коллизий с core C++ типами; для PS-Information в 74 поля AvpFieldMask расширен до 128 бит.
- Enum/flags audit (R19): добавлены enum-каталоги RFC6733 (`Result-Code` 33, `Experimental-Result-Code` 148, `Inband-Security-Id` 2), TS29.336 `Event-Handling`, 15 named-Unsigned32 enum-каталогов TS29.212/214/217, а также flags для Session-Binding, OC-Feature-Vector/OC-Peer-Algo, Reachability-Type, IMEI-Change, Preferred-Data-Mode, 10 TS29.272 bitmask, HSS-Cause/S6t-HSS-Cause/Battery-Indicator, Reporting-Trigger и 3 TS29.273 mask. Итого 99 flags / 429 bits. Не смоделированы глобально: `Feature-List` (семантика по Application-ID/Feature-List-ID), `List-Of-Measurements` (per-RAT bitmap) и `Absent-User-Diagnostic-SM` (текстовая ссылка на TS23.040 §3.3.2 без числовых кодов).

## Сборка

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

На Windows проверено с MSYS2 clang64: `D:\msys64\clang64\bin` в `PATH`, компилятор `clang++` 23.1.8.

## Проверки качества

```powershell
python runClangFormat.py
python runClangTidy.py --build-dir build
python runCppcheck.py --build-dir build

# из контейнера проекта, где лежит generator/
python generator/generate.py --check
python generator/generate.py --check --strict-registry
python -m unittest discover -s generator -p "test_*.py"
```

- `runClangFormat.py` проверяет только рукописные C++ файлы. Generated-заголовки форматирует генератор с `ColumnLimit: 0` (без переноса длинных строк) и в проверку форматирования не входят.
- `cpp_utils` подтягивается через `FetchContent` с закреплённым commit. Для офлайн-сборки: `-DFETCHCONTENT_SOURCE_DIR_CPP_UTILS=<path>`.
- При `BUILD_TESTING` подключается GoogleTest `v1.18.0`.
- Сгенерированные заголовки коммитятся, но вручную не редактируются; `--check` ловит расхождение с генератором.

## Не-цели

- транспорт и фрейминг TCP/SCTP, установление соединений;
- хранение состояния сессий, Hop-by-Hop routing, детекция дублей;
- полноценный DRA/relay и политика сетевой маршрутизации;
- проверка бизнес-правил: согласованность Application-ID с Auth-/Acct-Application-Id и Vendor-Specific-Application-Id относится к бизнес-логике, а не декодеру;
- проверка позиционного порядка AVP сверх CCF-полей: декодер принимает AVP в любом порядке, encoder сохраняет CCF-порядок;
- реализация всех 3GPP-приложений в первом релизе.

## Ссылки

- [Генератор и reviewed-грамматики](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/README.md)
- [OpenSpec-спеки проекта](https://github.com/Wintari/yet-another-pet-projects/tree/main/projects/fast-diam/spec/openspec/specs)
- [Дорожная карта покрытия](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/spec/openspec/roadmap.md)
