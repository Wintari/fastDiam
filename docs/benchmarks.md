# Бенчмарки

Замеры ниже измеряют работу кодека на одном host: разбор и сборку Diameter-сообщений, а не сетевой RTT и не пропускную способность Diameter-сервера.

## S6a ULR/ULA: fastDiam, go-diameter и openDiameter

Сравнительный микробенчмарк: WSL2 (Ubuntu 20.04), Intel Core i5-12400, g++ 10.5.0, Go 1.27.5. На операцию — 20 000 итераций × 5 trials, по 5 независимых interleaved rounds; в таблице медиана медиан, ns/операция. CPU affinity не фиксировалась; отдельный pinned-прогон подтвердил тот же порядок. Замер от 2026-12-28, fastDiam HEAD `69e99fd`.

Вход — две wire-фикстуры: ULR 180 байт и ULA 116 байт. Decode включает разбор Diameter header и AVP, создание результата и его освобождение. Encode выполняется из уже разобранного сообщения в заранее выделенный буфер. Загрузка dictionary и чтение файлов не входят в замер.

| Операция | fastDiam, ns | go-diameter, ns | openDiameter, ns | fastDiam vs go | fastDiam vs openDiameter |
| --- | ---: | ---: | ---: | ---: | ---: |
| decode ULR | **210.3** | 929.9 | 40 568.0 | 4.42× | 192.87× |
| decode ULA | **155.6** | 647.7 | 26 164.5 | 4.16× | 168.13× |
| encode ULR | **32.1** | 321.0 | 1 448.1 | 10.00× | 45.14× |
| encode ULA | **24.0** | 214.6 | 936.9 | 8.94× | 39.01× |

- fastDiam: `BlockAllocator<4096, 4096, 1024>`; декодер и энкодер — из этого репозитория.
- go-diameter: `diam.ReadMessage(..., dict.Default)` и `Message.WriteTo`.
- openDiameter 1.0.7-i: собран из исходников с ACE 6.4.5 / Boost 1.71 / OpenSSL 1.1; используется старый S6a dictionary. Это конкретная старая версия, а не лучший доступный openDiameter.
- Для g++ 10.5 при сборке fastDiam использовались временные compatibility shim для `std::bit_cast` и structural NTTP; в код библиотеки они не входят.

Абсолютные значения не переносятся на другие сообщения, компиляторы или платформы. Это узкий S6a-срез; для оценки общего случая важны размер и вложенность сообщения (см. ниже).

### Дополнительные внутренние замеры

- **S6a shapes, 16 типов сообщений** (AIR/AIA, CLR/CLA, NOR/NOA, PUR/PUA и четыре пары ULR/ULA/IDR/IDA в small/large вариантах): decode 104–1487 ns, encode 20–412 ns. Large-формы с сотнями вложенных AVP ожидаемо дороже small.
- **S6a flow, attach-initial** (AIR → AIA → ULR_S → ULA_S): decode 713.8 ns на последовательность, 178.4 ns/сообщение; encode 238.8 ns.
- **S6a flow, mobility-inter-mme** (ULR_S → CLR → CLA → ULA_S): decode 596.6 ns, 149.1 ns/сообщение; encode 183.0 ns.
- **Repeated-storage microbenchmark:** при N ≤ 10 элементов contiguous array не проигрывает intrusive list и быстрее на чтении при N ≥ 5 (N=10: 3.4 vs 5.6 ns). Это синтетический замер раскладки, не полный decode.

Методика, все результаты и сырые CSV лежат в локальном каталоге `benchmarks/` (он исключён из Git). Снимок-источник: `benchmarks/perfRevalidation-2026-12-28.md`, `benchmarks/messageShapesResults.md`, `benchmarks/attachMobilityResults.md` и `benchmarks/README.md`.
