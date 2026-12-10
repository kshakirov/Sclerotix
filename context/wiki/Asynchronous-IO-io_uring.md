[[English|Asynchronous-IO-io_uring]] | [[Русский|Asynchronous-IO-io_uring-RU]]

# Asynchronous I/O (io_uring)

Status: research and implementation have begun. Decision: [[ADR-0012 — Native Asynchronous I/O|ADR-0012-Native-Asynchronous-IO]].

Develop the native subsystem in C23 under `native/`, independently of Python
and Sclerotix. Use Linux system calls and the Linux UAPI directly, without
`liburing` or other third-party libraries.

Implement ring queues, memory mapping, operation submission, completion
processing and the required synchronization. The subsystem must be testable
without Python. Add the native CPython binding once a functional interface
has been established.

Integration is defined in [[ADR-0014 — Asynchronous File I/O in the Event Pool|ADR-0014-Asynchronous-File-IO-Event-Pool]]: one independent child I/O task per
reading session, CTX communication, and the next chunk only on user request.
Completion notifications are to use the io_uring descriptor registered
with the existing epoll instance.

The decision was accepted on 2026-12-02; integration is not implemented yet.
The epoll experiment and the specific memoryview lifetime safety mechanism
remain to be completed. This document does not change Event Pool code.

[[Research]] · [[Event Pool|Event-Pool]]

## ADR-0014 refinement dated 2026-12-10

The Python read task owns the buffer. The native module obtains its address and size through the Python Buffer Protocol and returns `user_id` and `result`; Python creates memoryview. No C-side task-to-buffer mapping is introduced.

The mechanism retaining buffer address and lifetime until completion remains open. Full decision: [[ADR-0014|ADR-0014-Asynchronous-File-IO-Event-Pool]].
