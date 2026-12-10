# Native I/O — caller contract / Контракт вызывающего кода

## Русский

Текущий интерфейс предназначен для явного управления из одного Event Pool.

- Инициализировать кольцо один раз при запуске.
- Отправлять задания и получать завершения только пока кольцо существует.
- Завершить отправленные операции до уничтожения кольца.
- Вызвать уничтожение один раз при остановке; после этого интерфейсом не пользоваться.
- Для чтения передавать корректный файловый дескриптор и неотрицательный файловый офсет.
- Python-задача владеет записываемым непрерывным буфером. Размер чтения берётся из буфера.
- Задача создаёт `memoryview` буфера, передаёт его в обёртку и удерживает его до CQE, включая отмену задачи.
- Пока чтение выполняется, не освобождать, не изменять размер, не освобождать удерживаемый view через `release()` и не переиспользовать буфер для другой операции.
- После завершения обработать только фактически прочитанные байты. При переиспользовании буфера прежние view увидят новые данные; для сохранения содержимого нужна явная копия.
- Получение завершения вызывается без ID: возвращается `None` либо `(user_id, result)`. Положительный result — число байтов, 0 — EOF, отрицательный — код ошибки завершённой операции.

Это предусловия вызывающего кода. Дополнительные защиты от повторного init/destroy сейчас не вводятся. Ошибки системных вызовов и выделения памяти остаются реальными ошибками реализации и должны обрабатываться.

### Предложение по обёртке — ещё не реализовано

Python-задача удерживает собственный memoryview до CQE. C получает временный экспорт через Buffer Protocol, передаёт адрес в `submit_read` и освобождает свой экспорт через `PyBuffer_Release` после вызова, на обоих путях возврата. Удерживаемое Python-представление продолжает сохранять память и стабильность адреса; освобождение временного экспорта не освобождает сам буфер.

Таблица соответствия задач и буферов в C не нужна. Сейчас временный экспорт ещё не освобождается, а тест передаёт bytearray напрямую. Перед добавлением release нужно реализовать описанный контракт удержания в Python.

Решение: [ADR 0014](../doc/adr/0014_async_file_io_event_pool.md), изменение от 2026-12-10.

## English

The current interface is intended for explicit control from one Event Pool.

- Initialize the ring once at startup.
- Submit requests and retrieve completions only while the ring exists.
- Complete submitted operations before destroying the ring.
- Destroy it once at shutdown; do not use the interface afterward.
- Supply a valid file descriptor and a nonnegative file offset.
- The Python task owns a writable contiguous buffer. Read length comes from that buffer.
- The task creates a memoryview, passes it to the wrapper and retains it until the CQE, including task cancellation.
- While reading, do not free or resize the buffer, explicitly release the retained view, or reuse the buffer for another operation.
- After completion, process only the actual bytes read. Reusing the buffer changes data visible through earlier views; retaining contents requires an explicit copy.
- Completion retrieval takes no ID and returns `None` or `(user_id, result)`. A positive result is the byte count, zero is EOF, and a negative value is a completed operation's error code.

These are caller preconditions. Additional repeated-init/destroy guards are not being introduced now. System-call and allocation failures remain real implementation errors that require handling.

### Wrapper proposal — not implemented yet

The Python task retains its own memoryview until the CQE. C obtains a temporary export through the Buffer Protocol, passes the address to `submit_read`, and releases its own export through `PyBuffer_Release` after the call on both return paths. The retained Python view continues to keep memory and its address valid; releasing the temporary export does not free the buffer.

No C-side task-to-buffer mapping is needed. Currently the temporary export is not released, and the test passes bytearray directly. Implement the Python retention contract before adding release.

Decision: [ADR 0014](../doc/adr/0014_async_file_io_event_pool.en.md), amendment dated 2026-12-10.

