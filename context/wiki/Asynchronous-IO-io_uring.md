[[English|Asynchronous-IO-io_uring]] | [[Русский|Asynchronous-IO-io_uring-RU]]

# Asynchronous I/O (io_uring)

Status: a possible research direction. Integration is not implemented;
the mechanism and interface have not been agreed upon.

The current Event Pool uses socket readiness through epoll.
Moving to an I/O completion model requires a separate decision:
how to associate operations with tasks, preserve buffer lifetimes,
and handle completion and cancellation.

This page reserves a place for research; it does not define the current
implementation. It does not call for changes to the HTTP pipeline or scheduler now.

[[Research]] · [[Event Pool|Event-Pool]]
