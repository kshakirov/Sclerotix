[[English|Home-EN]] | [[Русский|Home-RU]]

# Sclerotix

Рабочая документация проекта: устройство системы, принятые решения и исследования.
Статус структуры: 2026-11-23.

## Architecture

[[Architecture|Architecture-RU]]

- [[Event Pool|Event-Pool-RU]] — очередь готовых задач, epoll и исполнение шагов.
- [[HTTP Pipeline|HTTP-Pipeline-RU]] — стадии соединения и потоковая обработка.

## Engineering Decisions

[[Engineering Decisions|Engineering-Decisions-RU]]

- [[ADR-0010 — Cooperative Event Pool|ADR-0010-Cooperative-Event-Pool-RU]]
- [[ADR-0011 — Deadline & Timers|ADR-0011-Deadline-and-Timers-RU]]

- [[ADR-0012 — Нативная подсистема асинхронного I/O|ADR-0012-Native-Asynchronous-IO-RU]]

- [[ADR-0014 — Асинхронный файловый I/O в Event Pool|ADR-0014-Asynchronous-File-IO-Event-Pool-RU]]

## Research

[[Research|Research-RU]]

- [[User Task Scheduling|User-Task-Scheduling-RU]]
- [[Asynchronous I/O (io_uring)|Asynchronous-IO-io_uring-RU]]

В разделах также собраны прежние архитектурные материалы, методология и
экспериментальная программа. Исходные страницы сохранены.

Исторические документы пока остаются на исходном языке.
