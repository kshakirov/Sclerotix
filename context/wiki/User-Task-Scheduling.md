[[English|User-Task-Scheduling]] | [[Русский|User-Task-Scheduling-RU]]

# User Task Scheduling

Status: research; the contract for background user tasks is not defined.

The HTTP handler remains part of the connection task. A separate mechanism
for yielding and resuming that handler is not being introduced now.
For long-running independent work, a handler could spawn a background task
with its own state and lifetime. This is a direction, not an implemented API.

Task creation, continuation storage, readiness, yielding and completion remain
to be defined. The representation is still open.
Execution remains cooperative: a step must voluntarily return control.

[[Event Pool|Event-Pool]] ·
[[ADR-0010|ADR-0010-Cooperative-Event-Pool]] ·
[[Event Machine and Continuations (Russian)|sclerotix-event-machine-runtime-continuations]]
