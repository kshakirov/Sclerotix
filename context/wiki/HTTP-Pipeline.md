[[English|HTTP-Pipeline]] | [[Русский|HTTP-Pipeline-RU]]

# HTTP Pipeline

A client connection is one task with shared state and replaceable steps.
ACCEPT creates it; processing then follows READ → HANDLE → WRITE → DONE.
READ ↔ HANDLE transitions repeat for fragmented input.

- **READ:** nonblocking `recv(1024)`, streaming parser invocation, and storing
  parser status, the Arena fragment and recognition data in the task.
  The user handler is selected after URL recognition.
- **HANDLE:** invoke the handler with request data, the body fragment,
  an input-body completion flag and the context. Return to reading if needed;
  otherwise store the response and proceed to writing.
- **WRITE:** send the stored response; after a partial send, retain the
  remainder and wait for EPOLLOUT.
- **DONE / ERROR:** unregister the fd, close the socket and remove the session.

The user handler's `finished` parameter means that parsing of the input body
has completed, not that arbitrary user computation has finished.
An Arena fragment is valid until the next parser call: consumers must explicitly
ensure its lifetime if they need to retain its data.

The HTTP handler remains a step of the connection task.
Long-running independent work belongs to [[User Task Scheduling|User-Task-Scheduling]].
Overall loop: [[Event Pool|Event-Pool]].
