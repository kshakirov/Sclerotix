[[English|ADR-0014-Asynchronous-File-IO-Event-Pool]] | [[Русский|ADR-0014-Asynchronous-File-IO-Event-Pool-RU]]

# ADR-0014. Integration of Asynchronous File I/O into the Event Pool

**Status:** Accepted  
**Date:** 2026-12-02  
**Related decision:** [[ADR-0012 — Native Asynchronous I/O|ADR-0012-Native-Asynchronous-IO]]

## 1. Context

Sclerotix uses a single-threaded cooperative task execution model based on the Event Pool and epoll.

Asynchronous file I/O must be integrated while preserving the existing execution model, context-based task communication, and minimal dependencies.

Asynchronous I/O is implemented using Linux io_uring. The entire io_uring interaction mechanism is implemented in C.

## 2. Architectural Principles

- A single Event Pool for all task types.
- Single-threaded cooperative execution.
- Independent I/O tasks.
- Task communication through shared context.
- Demand-driven chunk-based reading.
- Independent resource management by each I/O task.
- No intermediate data copying.
- No additional application-level threads or schedulers.

## 3. User Contract

A user task specifies three elements:

```python
(path, operation, callback)
```

Where:

- `path` is the file path;
- `operation` is the requested I/O operation;
- `callback` is the data handler.

File reading is the first operation to be implemented.

The user task submits the operation description through the existing CTX mechanism.

The user does not manage file descriptors, buffers, offsets, or io_uring operations.

## 4. Task Model

An independent child I/O task is created to execute the operation.

A read task contains:

- a reference to its parent task;
- a reference to the parent task's CTX;
- the file path;
- the callback;
- its own execution state;
- internal file I/O state.

The parent task maintains an array of references to its child I/O tasks.

```text
              Parent Task
                   |
                   | children[]
                   |
          +--------+--------+
          |                 |
      I/O Task 1        I/O Task 2
```

A single read task handles the entire file reading session.

A new task is not created for every chunk.

## 5. CTX-Based Communication

The shared context acts as a communication channel between the parent task and the read task.

```text
Parent Task <------ CTX ------> Read Task
```

The CTX reference is passed when the read task is created.

The parent task reference is used to wake the parent through the existing Event Pool mechanism.

Single-threaded execution and coordinated state transitions eliminate the need for locks or atomic operations when communicating through CTX.

## 6. Reading Protocol

1. The user task places the operation description into CTX.
2. The Event Pool creates a read task.
3. The user task enters a waiting state.
4. The read task opens the file and initiates a chunk read.
5. The read task waits for operation completion.
6. Upon completion, the read task receives the data.
7. The read task executes the user-provided callback.
8. The callback result is placed into CTX.
9. The parent task returns to the ready queue.
10. The read task waits for the next request.
11. The user task processes the result and decides whether to continue or terminate reading.

The next chunk is never read automatically.

Continuation is always initiated by the user task.

## 7. CTX State Protocol

The logical communication protocol contains the following statuses:

| Status | Purpose |
|---|---|
| `IO_READ` | Read request |
| `IO_READY` | Result available |
| `IO_STOP` | User-initiated termination |
| `IO_EOF` | End of file reached |
| `IO_ERROR` | Operation failure |

Communication protocol statuses are separate from internal Event Pool task execution states.

Constant names are preliminary.

## 8. Read Task Automaton

```text
OPEN
  |
WAIT_OPEN
  |
READ <------------------+
  |                     |
WAIT_READ               |
  |                     |
CALLBACK                |
  |                     |
PUBLISH_RESULT          |
  |                     |
WAIT_REQUEST -----------+
  |
TERMINATE
  |
DONE
```

EOF, an error, or a termination request initiates task termination.

The read task is an independent finite-state automaton.

## 9. io_uring Integration with the Event Pool

The io_uring file descriptor is registered with the existing epoll instance using EPOLLIN.

```text
                  Event Pool
                      |
                    epoll
                      |
          +-----------+-----------+
          |                       |
      Socket Events         io_uring Events
          |                       |
      HTTP Tasks              I/O Tasks
```

When an io_uring event is received:

1. The Event Pool retrieves completed operations through the native module.
2. The corresponding I/O task is identified using `user_data`.
3. The task is placed into the ready queue.
4. Result processing is performed during its next execution quantum.

No separate event loop, periodic polling, or additional application-level threads are introduced.

## 10. Python/C Boundary

### C

The native module is fully responsible for:

- io_uring creation and destruction;
- shared memory mapping;
- Submission Queue management;
- Completion Queue management;
- operation submission;
- completion retrieval;
- kernel synchronization;
- obtaining the Python buffer address and size through the Python Buffer Protocol;
- returning the task identifier and operation result.

The implementation uses Linux UAPI and system calls without a liburing dependency.

### Python

Python is responsible for:

- the Event Pool;
- task creation and scheduling;
- I/O task automata;
- CTX-based communication;
- task relationship management;
- user callback execution;
- read-task buffer ownership, lifetime management and memoryview creation.

## 11. Memory Management

**Updated 2026-12-10.** The original C-side buffer ownership model is superseded by the amendment below.

The Python read task owns and allocates the buffer and creates a `memoryview` over the actual bytes read after completion. The native module obtains the address and size through the Python Buffer Protocol and returns `user_id` and signed `result`.

Buffer address and lifetime must remain valid until operation completion, including task cancellation. The native module maintains no task-to-buffer mapping. The specific memory retention mechanism remains open.

Data is passed without additional copying. Previously issued views may change when the buffer is reused. Retaining data requires a copy:

```python
saved_data = bytes(view)
```

## 12. Task Termination

A read task may terminate due to:

- a user request;
- end of file;
- an I/O error;
- parent task termination.

When a parent task terminates, the Event Pool initiates termination of all its child I/O tasks.

A termination request does not imply immediate task destruction.

The task continues to be serviced by the Event Pool until all submitted operations have safely completed and its resources have been released.

A buffer must not be freed while it is used by the kernel or remains accessible through a valid Python view.

Only after the required operations have completed and resources have been released does the task transition to DONE.

## 13. Consequences

Asynchronous file I/O becomes part of the existing Event Pool architecture rather than a separate execution subsystem.

I/O tasks are equal participants in cooperative computation.

The user controls data processing logic without managing technical I/O details.

Demand-driven reading provides natural backpressure.

The native module isolates kernel interaction from user logic.

The architecture permits future extension to write operations without changing the fundamental task communication principles.

## 14. Verification Criteria

- Registration of the io_uring descriptor with epoll.
- Completion notification without periodic polling.
- Reading a file in multiple chunks.
- Callback execution for each received chunk.
- Result delivery through CTX.
- No automatic reading of the next chunk.
- Correct EOF and error handling.
- User-initiated read termination.
- Child task termination upon parent termination.
- Safe buffer and memoryview lifetime management.
- Concurrent servicing of HTTP and file I/O tasks by a single Event Pool.

## Unverified Mechanisms

- Registering io_uring with epoll is an accepted architectural decision; the experiment has not been performed yet.
- Under the amendment dated 2026-12-10, the mechanism retaining the Python buffer address and lifetime until completion remains undefined.

## Amendment dated 2026-12-10 — Buffer Ownership

**Status:** Accepted. Amendment to ADR-0014; no new ADR.

### 1. Context

The original decision assumed that read buffers would be allocated by the native C module and exposed to Python through `memoryview`.

This approach requires additional buffer lifetime management and task-to-buffer associations.

However, each read task already maintains its own state and is the natural owner of its resources.

### 2. Engineering Decision

Buffer ownership is transferred from the native module to the Python read task.

Each read task independently:

- determines the buffer size;
- allocates the buffer;
- passes it to the native read function;
- manages its lifetime;
- creates a `memoryview` over the actual bytes read after completion;
- passes the data view to the user callback.

The native module obtains the buffer address and size through the Python Buffer Protocol.

The native module returns the operation completion result:

- `user_id` — task identifier;
- `result` — number of bytes read, EOF, or a negative error code.

### 3. Separation of Responsibilities

| Component | Responsibility |
|---|---|
| Linux / io_uring | I/O operation execution |
| C Native Module | Operation submission and completion retrieval |
| Python Read Task | Buffer ownership and read management |
| User Task | Data processing through `memoryview` |

### 4. Invariants

- The native module does not manage task buffers.
- The native module maintains no task-to-buffer mapping.
- The buffer address remains unchanged until the I/O operation completes.
- The buffer is not released while an operation remains outstanding, including during task cancellation.
- `memoryview` is created on the Python side.
- Read data is transferred without additional copying.
- Previously exposed `memoryview` contents may change when the buffer is reused.

### 5. Consequences

- Reduced native module complexity.
- No duplicated state between Python and C.
- Independent buffer sizing for each task.
- Use of the C `submit_task` interface for read and write operations.
- Continued reusability of the native core from other programming languages.

### 6. Open Technical Questions

The mechanism guaranteeing Python buffer address stability and lifetime until asynchronous operation completion remains to be determined.

**Core architectural principle:** the resource belongs to the task; the operation execution mechanism does not own it.
