# Ro — TS 32.299 V19.0.0

- **C++ namespace:** `fastdiam::ro`
- **Application-ID:** `4`
- **Спецификация:** TS 32.299 — Rf / Ro V19.0.0
- **Грамматика:** [projects/fast-diam/generator/sources/ts32299.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts32299.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/ro)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`ReAuthRequest`](rar.hpp) | 258 | Request |
| [`ReAuthAnswer`](raa.hpp) | 258 | Answer |
| [`CreditControlRequest`](ccr.hpp) | 272 | Request |
| [`CreditControlAnswer`](cca.hpp) | 272 | Answer |

## Особенности поддержки

TS 32.299 V19.0.0: Rf/Ro charging: 6 CCF — ACR/ACA (271) расширены полями Service-Context-Id, Service-Information и Experimental-Result в существующих RFC 6733 блоках; CCR/CCA (272) и RAR/RAA (258) добавлены как app-id 4 в namespace `ro`; 472 AVP (101 Grouped), 103 enum-каталога. По решению пользователя исключены undefined-поля Network-Element, Submission-Timestamp, Monitored-HPLMN-Identifier и конфликтующий M2M-Information; RAN-Start/End-Time переименованы в RAN-Start/End-Timestamp, 10 ссылок приведены к именам TS32.299, а `Filter-Id` коллизии TS29.345 локально назван PC6PC7-Filter-Id. `Message-Type`/`Message-Class` получили локальные `Charging-*` имена из-за коллизий с core C++ типами; для PS-Information в 74 поля AvpFieldMask расширен до 128 бит.
