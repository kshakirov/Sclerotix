# Issue #14 — Research Task: Formal Event Pool Model in nuXmv

https://github.com/kshakirov/Sclerotix/issues/14

## 1. Цель / Objective

**RU:** Построить формальную модель кооперативного планировщика Event Pool проекта Sclerotix, исследовать жизненный цикл задач и проверить корректность переходов средствами nuXmv.

**EN:** Develop a formal model of the Sclerotix cooperative Event Pool scheduler, investigate task lifecycles, and verify state transitions using nuXmv.

## 2. Математическая модель / Mathematical Model

**RU:** Система рассматривается как один глобальный конечный автомат. Его состояние образуется произведением состояний нескольких сущностей.

**EN:** The system is modeled as a single global finite-state machine. Its state is the product of the states of several entities.

\[
S = S_{\text{EventPool}} \times S_{\text{Task}} \times S_{\text{Queue}}
\]

Сущности / Entities:

- **Event Pool:** цикл событий и диспетчеризация / event loop and dispatching.
- **Task:** клиентская задача / client task.
- **Run Queue:** очередь готовых задач / ready-task queue.
- **External Inputs:** сигналы готовности ввода-вывода / I/O readiness signals.

## 3. Начальные состояния / Initial States

**Event Pool:** `dispatch`, `poll`, `create_task`

**Task:** `absent`, `wait_read`, `reading`, `wait_handle`, `handling`, `wait_write`, `writing`, `done`

**Run Queue:** `empty`, `non_empty`

**External Inputs:** `request`, `read_ready`, `write_ready`

**RU:** Состояние отдельной сущности не тождественно полному состоянию глобального автомата.

**EN:** The state of an individual entity is not identical to the complete state of the global automaton.

## 4. Первый переход / First Transition

**RU:** Если Event Pool находится в состоянии `create_task`, а клиентская задача — в состоянии `absent`, задача переходит в `wait_read`.

**EN:** If the Event Pool is in `create_task` and the client task is in `absent`, the task transitions to `wait_read`.

Регистрация сокета в `epoll` пока абстрагируется.

Socket registration with `epoll` is abstracted away at this stage.

## 5. План исследования / Research Plan

1. **Read readiness:** переход по сигналу `read_ready` / transition triggered by `read_ready`.
2. **Scheduling:** постановка задачи в очередь и выделение кванта / task enqueueing and quantum allocation.
3. **Reading:** чтение, повторное ожидание или переход к обработке / reading, repeated waiting, or transition to handling.
4. **Handling:** обработка запроса / request processing.
5. **Writing:** готовность к записи, запись ответа / write readiness and response writing.
6. **Termination:** завершение жизненного цикла задачи / task lifecycle termination.
7. **Verification:** проверка инвариантов, безопасности и живости / verification of invariants, safety, and liveness properties.

## 6. Методология / Methodology

**RU:**

- Строить модель постепенно, по одному переходу.
- Сначала определять семантику, затем формализовать её в nuXmv.
- Проверять свойства и анализировать контрпримеры.
- Не копировать структуру Python-кода механически.
- После проверки модели сопоставить её с реализацией Sclerotix.

**EN:**

- Develop the model incrementally, one transition at a time.
- Establish semantics before formalizing transitions in nuXmv.
- Verify properties and analyze counterexamples.
- Do not mechanically reproduce the Python implementation.
- Compare the verified model with the Sclerotix implementation.

## 7. Критерии завершения / Acceptance Criteria

**RU:** Модель описывает полный жизненный цикл одной клиентской задачи, включая ожидание I/O, планирование, исполнение и завершение. Основные свойства сформулированы и проверены в nuXmv; контрпримеры исследованы.

**EN:** The model describes the complete lifecycle of a single client task, including I/O waiting, scheduling, execution, and termination. Core properties are specified and verified in nuXmv, with counterexamples investigated.

## 8. Текущее состояние / Current Status

**RU:** Создана начальная модель `nuXmv/event_pool.smv`. Определены базовые сущности и начат переход `absent → wait_read` при `create_task`.

**EN:** The initial `nuXmv/event_pool.smv` model has been created. Core entities are identified, and the `absent → wait_read` transition under `create_task` has been started.

**Принцип / Principle:** Model → Verify → Implement → Validate.
