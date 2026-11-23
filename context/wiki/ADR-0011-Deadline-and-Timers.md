[[English|ADR-0011-Deadline-and-Timers]] | [[Русский|ADR-0011-Deadline-and-Timers-RU]]

# ADR 0011: Timers and Absolute Session Deadlines

## Status

Accepted for implementation. The timer queue and expiration handling are not
implemented yet; timestamps alone do not provide a timeout.

Date: 2026-11-23. Extends [[ADR 0010|ADR-0010-Cooperative-Event-Pool]].

## Context

An HTTP session needs a total lifetime limit independent of incoming data.
The time source must be monotonic.

## Decision

Use `time.monotonic()`, storing time in seconds. This is the agreed replacement
for the initial `time.monotonic_ns()` proposal; nanosecond values are not
required for the current task.

At session creation:

```python
session["created"] = time.monotonic()
session["deadline"] = session["created"] + TTL_SECONDS
session["finished"] = None
```

For now, `TTL_SECONDS` is a configurable global parameter, initially `60.0`.
On completion, record `finished` using the same clock.

Store timers in a minimum priority queue using `heapq`:

```text
(deadline, session_id)
```

`session_id` identifies a particular session: an OS-reused file descriptor
alone cannot identify an old timer entry. Agree on the identifier representation
when implementing the queue.

The nearest deadline sets the upper bound on `epoll.poll()` waiting.
When ready tasks exist, the wait remains zero. After control returns to the loop,
check expired deadlines and terminate expired active sessions, releasing resources.

Timestamps are also allowed on the ACCEPT session. A listener's `deadline`
does not itself mean that HTTP TTL should close it: automatic expiration at this
stage applies to client HTTP sessions.

## Invariants

- For a completed session, `created <= finished`.
- Client activity does not extend the absolute deadline.
- An expired session is closed at most once.
- A timer entry for a completed session does not cause it to be processed again.
- A timer is handled at the next return of control to the Event Pool after
  expiration; wakeup precision is limited by the waiting mechanism and OS scheduling.

## Limitation

A timer does not interrupt executing user code. If a step does not return control,
the Event Pool cannot handle expiration until it returns.
