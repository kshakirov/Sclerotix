[[English|Event-Pool]] | [[Русский|Event-Pool-RU]]

# Event Pool

Status: the cooperative loop works in the experimental `issue-10-radix` branch.
Sources: [event_pool.py](https://github.com/kshakirov/Sclerotix/blob/issue-10-radix/event_pool.py)
and [session.py](https://github.com/kshakirov/Sclerotix/blob/issue-10-radix/lib/event_pool/session.py).

`epoll` reports socket readiness; `run_queue` holds ready tasks.
The `queued` field prevents duplicate queue entries.
The loop calls the current `session["step"]` function; the task replaces it
when transitioning to another stage.

Each iteration executes at most `BUDGET` steps; its current value is 128.
When the queue is nonempty, epoll polling is nonblocking; otherwise the loop
waits for events. The budget does not limit the duration of a user call.

INIT runs outside the queue. The listener has an ACCEPT step; client tasks
follow the [[HTTP Pipeline|HTTP-Pipeline]]. The scheduler handles step results
for read/write waiting, HANDLE readiness, completion and errors.

The `created`, `deadline` and `finished` timestamps have been added.
The deadline queue and automatic deadline-based termination are not implemented yet.

Decisions: [[ADR-0010|ADR-0010-Cooperative-Event-Pool]],
[[ADR-0011|ADR-0011-Deadline-and-Timers]].
Issues: [#11 — Event Pool](https://github.com/kshakirov/Sclerotix/issues/11),
[#12 — timers](https://github.com/kshakirov/Sclerotix/issues/12).
