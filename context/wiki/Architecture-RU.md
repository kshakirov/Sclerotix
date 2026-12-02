[[English|Architecture]] | [[Русский|Architecture-RU]]

# Architecture

Описание текущего устройства. Решения и ограничения фиксируем в
[[Engineering Decisions|Engineering-Decisions-RU]], планы — в [[Research|Research-RU]].

- [[Event Pool|Event-Pool-RU]] — исполнение явных шагов задач.
- [[HTTP Pipeline|HTTP-Pipeline-RU]] — обработка клиентского соединения.

Принятая следующая интеграция: [[ADR-0014 — Асинхронный файловый I/O в Event Pool|ADR-0014-Asynchronous-File-IO-Event-Pool-RU]].
Это решение, а не описание уже работающего файлового I/O.

## Прежние материалы

- [[Архитектура ядра: исходное описание|kernel]] — исторический документ;
  описание памяти и парсеров не следует считать актуальным контрактом.
- [[Single-Pass Streaming Core: план перехода|Next Architecture Stage — Single-Pass Streaming Core]]
  — исходный план, а не утверждение о реализации всех перечисленных задач.
