# Zn — TS 29.109

- **C++ namespace:** `fastdiam::zn`
- **Application-ID:** `16777220`
- **Спецификация:** TS 29.109 — Zh / Zn / Zpn
- **Грамматика:** [projects/fast-diam/generator/sources/ts29109.md](https://github.com/Wintari/yet-another-pet-projects/blob/main/projects/fast-diam/generator/sources/ts29109.md)

[← README проекта](../../../../README.md) · [AVP-каталог](../../../avps/3gpp/zn)

## Сообщения

| Тип | Command code | Kind |
| --- | ---: | --- |
| [`BootstrappingInfoRequest`](bir.hpp) | 310 | Request |
| [`BootstrappingInfoAnswer`](bia.hpp) | 310 | Answer |

## Особенности поддержки

TS 29.109: Zpn CCF placeholder-коды разрешены по §6.0/§6.1 и TS29.230 (command 312, app 16777268); BIA CCF опечатка исправлена на `Bootstrapping-Info-Answer`; registry 402 alias: `NAF-Id` ← `NAF-Hostname`.

Соседние namespace этой спецификации: [`zh`](../zh/README.md), [`zpn`](../zpn/README.md).
