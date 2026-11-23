[[English|ADR-0010-Cooperative-Event-Pool]] | [[Русский|ADR-0010-Cooperative-Event-Pool-RU]]

# ADR 0010: Cooperative Event Pool Execution

## Status

Accepted. The existing architecture is documented retrospectively.

Recorded: 2026-11-23. Related issue: [#11](https://github.com/kshakirov/Sclerotix/issues/11).

## Context

The Event Pool receives events through `epoll` and executes ready tasks from
a single `run_queue`. The current task step is stored in `session["step"]`.
An HTTP connection follows ACCEPT → READ → HANDLE → WRITE → DONE.

## Decision

The Event Pool executes one task step at a time. Reads are limited to 1024 bytes
per call; writes are nonblocking. The number of step calls per iteration is
limited by `BUDGET`. Its current value is 128, not an immutable architectural
requirement.

To enter the next stage, the task assigns the corresponding `step`.
The step result tells the loop whether to wait for I/O, requeue a ready task,
or finish. This mechanism uses no generators, coroutines or `asyncio`.

## Consequences and limitations

- A user handler can block the entire Event Pool if it does not return control.
- `BUDGET` limits the number of steps, not the duration of a single call.
- Nonblocking writes do not themselves establish a quantitative write quantum.
- The scheduler does not guarantee forced preemption of user code.
- Controlling the duration of one step is a separate research task,
  outside this decision.
