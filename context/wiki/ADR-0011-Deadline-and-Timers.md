[[English|ADR-0011-Deadline-and-Timers]] | [[Русский|ADR-0011-Deadline-and-Timers-RU]]

# ADR 0011: Timers and Absolute Session Deadlines

## Status

Accepted; implementation is in progress. Basic deadline handling has been added;
a manual slow-transmission check was performed on 2026-11-24. Session identity
validation and stale-root cleanup are the next agreed stage.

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
(deadline, fd, session)
```

Refinement dated 2026-11-25: `session` is a strong reference to the specific
session. Validate the entry using `sessions.get(fd) is session`.
No separate identifier counter or additional dictionary is introduced.

Before computing the epoll wait, pop stale entries from the heap root until
a current entry is found or the heap becomes empty. Do not search inside the
heap to remove entries; combine cleanup with selecting the nearest deadline.

Cost: an entry retains the session and its associated context until it is
popped, even after the connection closes. Account for this in memory profiling.
The new entry format and identity check are agreed but not implemented yet.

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
