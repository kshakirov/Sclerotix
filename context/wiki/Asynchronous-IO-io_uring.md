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

The current Event Pool uses epoll. Define its integration with io_uring
in a separate architectural decision based on research results.

[[Research]] · [[Event Pool|Event-Pool]]
