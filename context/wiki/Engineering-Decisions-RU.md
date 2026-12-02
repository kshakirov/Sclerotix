[[English|Engineering-Decisions]] | [[Русский|Engineering-Decisions-RU]]

# Engineering Decisions

ADR фиксируют принятые решения, основания и ограничения.
Номера продолжают существующую последовательность `doc/adr/` в репозитории.

- [[ADR-0010 — Cooperative Event Pool|ADR-0010-Cooperative-Event-Pool-RU]]:
  существующий кооперативный механизм, зафиксирован задним числом.
- [[ADR-0011 — Deadline & Timers|ADR-0011-Deadline-and-Timers-RU]]:
  принято к реализации; наличие отметок времени не означает готовый тайм-аут.

- [[ADR-0012 — Нативная подсистема асинхронного I/O|ADR-0012-Native-Asynchronous-IO-RU]]: принято; C23 и Linux UAPI, независимо от Python.

- [[ADR-0014 — Асинхронный файловый I/O в Event Pool|ADR-0014-Asynchronous-File-IO-Event-Pool-RU]]: принято; дочерние I/O-задачи, CTX, чтение по запросу; интеграция ещё не реализована.

Более ранние ADR 0001–0009 находятся в каталоге `doc/adr/` основного проекта.
Методология проверки:
[[Model, Proof, Conformance|Rigorous Engineering Methodology — Model, Proof, Conformance]].

[[Architecture|Architecture-RU]] · [[Research|Research-RU]]

## Двуязычная документация

Обе языковые версии решения обновляем одним коммитом Wiki.
Если перевод отстал, явно отмечаем это в начале страницы и даём ссылку
на актуальную версию.
