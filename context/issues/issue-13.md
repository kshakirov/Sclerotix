# Issue #13 — Native: asynchronous I/O subsystem with io_uring (C23, Linux UAPI)

https://github.com/kshakirov/Sclerotix/issues/13

## Русский

Начинаю нативную подсистему асинхронного I/O по ADR 0012: C23, системные вызовы Linux и Linux UAPI напрямую, без liburing и других сторонних библиотек.

Сначала самостоятельный рабочий интерфейс и тесты в native/, независимо от Python и Sclerotix. Затем — нативный модуль CPython. Способ интеграции с Event Pool определим отдельным ADR по результатам исследования.

- [ ] Независимая сборка и минимальные C-тесты.
- [ ] Создание io_uring, отображение памяти и освобождение ресурсов.
- [ ] Управление кольцевыми очередями и необходимая синхронизация.
- [ ] Передача операций и получение результатов.
- [ ] Проверка самостоятельного интерфейса без Python.
- [ ] Подключение работоспособного интерфейса через модуль CPython.

[ADR 0012](https://github.com/kshakirov/Sclerotix/wiki/ADR-0012-Native-Asynchronous-IO-RU).
Файл: doc/adr/0012_native_async_io.md.

## English

Starting the native asynchronous I/O subsystem under ADR 0012: C23, Linux system calls and the Linux UAPI directly, without liburing or other third-party libraries.

First establish a standalone functional interface and tests in native/, independent of Python and Sclerotix. Then add the native CPython extension. Define Event Pool integration through a separate ADR based on research results.

- [ ] Independent build and minimal C tests.
- [ ] io_uring setup, memory mapping and resource cleanup.
- [ ] Ring queue management and required synchronization.
- [ ] Operation submission and completion processing.
- [ ] Standalone interface verification without Python.
- [ ] Expose the functional interface through a CPython extension.

[ADR 0012](https://github.com/kshakirov/Sclerotix/wiki/ADR-0012-Native-Asynchronous-IO).
File: doc/adr/0012_native_async_io.en.md.
