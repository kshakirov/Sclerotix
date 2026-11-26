[[English|ADR-0012-Native-Asynchronous-IO]] | [[Русский|ADR-0012-Native-Asynchronous-IO-RU]]

# ADR 0012: Native Asynchronous I/O Subsystem

## Context

Sclerotix uses its own cooperative Event Pool based on `epoll`. The next stage
of development is the investigation and implementation of asynchronous I/O
using Linux `io_uring`.

## Decision

- Develop the native subsystem in C23 independently of Python.
- Use Linux system calls and the Linux UAPI directly.
- Do not use `liburing` or other third-party libraries.
- Place source code, build infrastructure, and independent tests in the `native/` directory.
- Once a functional interface has been established, integrate the subsystem with
  Python through a native CPython extension module.

## Rationale

- Minimize external dependencies.
- Ensure transparency of interactions with the operating system kernel.
- Maintain control over memory, data structures, and synchronization.
- Understand the underlying mechanisms at the C language, ABI, operating system,
  and hardware levels.

## Consequences

We will independently implement ring queue management, memory mapping, operation
submission, completion processing, and the necessary synchronization mechanisms.

The native subsystem must be testable independently of Sclerotix and Python.

The integration of `io_uring` with the Event Pool will be defined in a separate
architectural decision based on the research results.

## Status

Accepted — research and implementation have begun.

Date: 2026-11-26.

Issue: [#13](https://github.com/kshakirov/Sclerotix/issues/13).
