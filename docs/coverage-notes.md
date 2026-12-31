# Общие заметки о покрытии

Этот файл дополняет [главный README](../README.md) и интерфейсные README в `fastdiam/messages/`: здесь собраны замечания, которые относятся сразу к нескольким namespace.

## Область

Грамматики основаны на RFC 6733 и 3GPP-спецификациях Rel-19; для части интерфейсов используется последняя доступная версия из исходных документов (заголовки grammar-файлов и README соответствующего namespace содержат версию). Подробности по конкретному namespace и перенесённые решения о поддержке — в его README.

```text
fastdiam/messages/3gpp/<namespace>/README.md   # сообщения, app-id и ограничения
fastdiam/messages/ietf/<family>/README.md      # RFC 6733 / generic wrappers
```

`TS 29.228` и `TS 29.328` — reference-only: они не задают собственных Diameter-сообщений. `TS 29.230` — реестр application-, command- и AVP-кодов, используется при validation. `TS 29.002` V19.1.0 — dependency-only: каталог `LCS-Capabilities-Sets` (AVP 2404 из TS 29.173, bits 0–4).

## Сквозные ограничения модели

- `Feature-List` — общий AVP с семантикой, зависящей от Application-ID/Feature-List-ID; глобальным bitmask-каталогом он не моделируется. Отдельные feature bits описаны в README соответствующих namespace.
- `List-Of-Measurements` — per-RAT bitmap, не глобальный flags-каталог.
- `Absent-User-Diagnostic-SM` — текстовая ссылка на TS 23.040 §3.3.2 без числовых кодов.
- Per-application M-bit overrides (например, `DRMP`, `OC-*`, `Load`, `PC5-RAT-Type` в TS 29.344/29.389) пока не выражаются глобальной моделью `AvpFlag::Mandatory`.
- Для зависимостей допускаются открытые enum-каталоги и wildcard-only группы (см. конкретный namespace).

## Поведение декодера

```text
Толерантный разбор: неизвестный mandatory AVP сохраняется как первая UnknownMandatoryAvpError,
но разбор продолжается до конца; известные поля до/после доступны при ошибке. Сохраняется только
первая ошибка, последующие игнорируются. Wildcard *[ AVP ] не создаёт typed-полей в Data;
неизвестный optional по-прежнему игнорируется/wildcard. Любая AVP-ошибка сохраняется первой и
разбор продолжается, пока граница следующего AVP известна; невалидный framing останавливает
только текущий уровень.
```

`Failed-AVP` (279) и `QoS-Parameters` (576) — wildcard-only AVP: их payload моделируется как raw `OctetString` (`view()` → span), а не как Grouped Data-структура. На wire они остаются Grouped TLV.

## Enum и flags

В ходе R19 enum/flags audit были добавлены enum-каталоги RFC 6733 (`Result-Code`, `Experimental-Result-Code`, `Inband-Security-Id`), `Event-Handling` из TS 29.336, named-Unsigned32 enum’ы TS 29.212/214/217 и ряд bitmask-каталогов TS 29.272/273/336. Текущий каталог: 385 enum-каталогов; 111 flag-каталогов (466 bits). Полные определения — в `generator/sources/*-enumerations.json` и `generator/sources/*-flags.json` в контейнере проекта на hub.

```text
Не смоделированы глобально: Feature-List (семантика по Application-ID/Feature-List-ID),
List-Of-Measurements (per-RAT bitmap) и Absent-User-Diagnostic-SM (текстовая ссылка TS 23.040 §3.3.2).
```
