[[English|Event-Pool]] | [[Русский|Event-Pool-RU]]

# Event Pool

Статус: кооперативный цикл работает в экспериментальной ветке
`issue-10-radix`. Исходники: [event_pool.py](https://github.com/kshakirov/Sclerotix/blob/issue-10-radix/event_pool.py)
и [session.py](https://github.com/kshakirov/Sclerotix/blob/issue-10-radix/lib/event_pool/session.py).

`epoll` получает готовность сокетов, `run_queue` хранит готовые задачи.
Поле `queued` предотвращает повторную постановку задачи в очередь.
Цикл вызывает текущую функцию `session["step"]`; задача меняет её при переходах.

За итерацию выполняется не более `BUDGET` шагов; текущее значение — 128.
При непустой очереди опрос epoll неблокирующий, при пустой цикл ожидает события.
Бюджет не ограничивает длительность отдельного пользовательского вызова.

INIT выполняется вне очереди. Слушатель имеет ACCEPT-шаг; клиентская задача
проходит [[HTTP Pipeline|HTTP-Pipeline-RU]]. Планировщик обрабатывает результаты
ожидания чтения/записи, готовности HANDLE и завершения/ошибки.

Временные отметки `created`, `deadline`, `finished` добавлены.
Очередь сроков и автоматическое завершение по deadline ещё не реализованы.

Решения: [[ADR-0010|ADR-0010-Cooperative-Event-Pool-RU]],
[[ADR-0011|ADR-0011-Deadline-and-Timers-RU]].
Работа: [#11 — Event Pool](https://github.com/kshakirov/Sclerotix/issues/11),
[#12 — таймеры](https://github.com/kshakirov/Sclerotix/issues/12).
