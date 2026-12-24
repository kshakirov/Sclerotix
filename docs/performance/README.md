# Sclerotix performance protocol

Сравнение GET Sclerotix и Uvicorn от 2026-12-22: [uvicorn-comparison-2026-12-22.md](uvicorn-comparison-2026-12-22.md).

## Пробный прогон нового event_pool.py

Сначала вручную запустить `python3 event_pool.py` из корня проекта.
В другом терминале, также из корня:

```bash
bash docs/performance/run_event_pool_smoke.sh
```

Скрипт не запускает и не останавливает сервер. Отправляет POST `/index.html`
с телом 16 байт на `127.0.0.1:8080`: 100 запросов/с, 5 секунд, максимум
два worker и два соединения генератора, без keep-alive. Все ответы должны
быть 200. Это функциональный smoke-прогон, не performance baseline.
Результаты и commit сохраняются в `var/performance/raw/event_pool_smoke/`.
Порт задаётся первым аргументом; `RATE` и `DURATION` можно переопределить.

Этот раздел задаёт постоянный протокол измерений latency и throughput. Он продолжает правило из экспериментальной программы:

> Сначала baseline. Потом одно изменение. Потом повторное измерение.

Документы и канонические запросы хранятся в git. Сырые результаты живут локально в `var/performance/` и не публикуются на GitHub.

## Что сравниваем

Минимальная регрессионная матрица состоит из трёх стабильных сценариев:

| request_id | Метод | Путь | Тело | Назначение |
|---|---|---|---:|---|
| `get_index_empty` | GET | `/index.html` | 0 B | запрос без тела |
| `post_index_16b` | POST | `/index.html` | 16 B | короткое фиксированное тело |
| `put_index_1k` | PUT | `/index.html` | 1024 B | тело, пересекающее вероятные транспортные границы |
| `put_index_5k` | PUT | `/index.html` | 5120 B | тело, заведомо не помещающееся в один `recv(1024)` |

Точное описание запросов находится в [requests.md](requests.md). Сценарий допускается в измерение только после функциональной проверки ожидаемого HTTP-статуса. Нельзя сравнивать серию успешных ответов с серией `404` или ошибок транспорта.

## Локальная структура данных

```text
var/performance/
├── summary.csv
└── raw/
    └── YYYY-MM-DD/
        └── request_id/
            └── run-NNN/
                ├── metadata.env
                ├── results.gob
                ├── samples.csv
                └── report.json
```

- `results.gob` — исходный результат Vegeta без преобразования.
- `samples.csv` — одна строка на запрос; это основная статистическая выборка.
- `report.json` — агрегаты Vegeta для быстрой проверки.
- `metadata.env` — условия конкретного прогона.
- `summary.csv` — одна строка на прогон для анализа изменений по датам и commit.

Форматы описаны в [schema.md](schema.md). Заголовок для локального `summary.csv` лежит в [summary-template.csv](summary-template.csv).

## Профиль baseline

Основной зафиксированный GET baseline снят на `pmd-pims-aio`:

```bash
PROFILE=baseline_remote_get_10k_10s
RATE=10000/s
DURATION=10s
RUNS=5
WORKERS=10
CONNECTIONS=100
KEEPALIVE=false
HTTP2=false
SERVER_CPU=3
VEGETA_CPUS=4,5,10,11
```

Условия машины и результаты находятся в
[machines/pmd-pims-aio.md](machines/pmd-pims-aio.md) и
[baseline-remote-get-10k-2026-10-06.md](baseline-remote-get-10k-2026-10-06.md).
Этот профиль является контрольным для эксперимента со streaming route hash.

Полная серия этого профиля на `pmd-pims-aio` запускается одной командой
из корня чистого рабочего дерева:

```bash
./docs/performance/run_remote_get_baseline.sh
```

Автоматизированная серия работает на порту `18082` и записывается как
отдельный профиль `baseline_remote_get_10k_10s_port18082`. Исторический
baseline от 2026-10-06 не переименовывается.

Скрипт сам:

- поднимает `ulimit -n` до `65535`;
- закрепляет Sclerotix за CPU `3`, а Vegeta — за CPU `4,5,10,11`;
- выполняет отдельный warm-up `5 s`;
- ждёт возврата `TIME_WAIT` к фоновому уровню;
- перезапускает сервер для каждого из пяти измеряемых прогонов;
- отклоняет прогон, если есть не-`200` ответы или transport errors;
- сохраняет raw-данные и metadata в `var/performance/raw/`;
- строит `series-summary.csv` и `combined-summary.json` по пяти прогонам;
- добавляет пять строк в локальную историю `var/performance/summary.csv`.

Скрипт не останавливает Storm: это внешнее изменение состояния, которое
выполняется вручную до запуска серии.

### POST baseline с фиксированным телом

Для `POST /index.html` используется тот же профиль нагрузки и изоляции,
но отдельные request и profile:

```bash
REQUEST_ID=post_index_16b
PROFILE=baseline_remote_post_16b_10k_10s_port18082
BODY_BYTES=16
RATE=10000/s
DURATION=10s
RUNS=5
WORKERS=10
CONNECTIONS=100
KEEPALIVE=false
HTTP2=false
SERVER_CPU=3
VEGETA_CPUS=4,5,10,11
```

Фиксированное тело берётся из
`docs/performance/requests/bodies/body-16b.txt`; перед запуском скрипт проверяет,
что файл существует и содержит ровно 16 bytes. Сервер поднимается отдельно для
warm-up и заново для каждого измеряемого прогона.

Первый проверочный прогон выполняется отдельно от полной серии:

```bash
RUNS=1 ./docs/performance/run_remote_post_16b_baseline.sh
```

По умолчанию запускается новый кооперативный `event_pool.py` на порту
`18082`. В начале вывода проверить строку `Server: event_pool.py`.
Для отдельной проверки старого сервера указать его явно:

```bash
SERVER_SCRIPT=run_performance_server.py RUNS=1 ./docs/performance/run_remote_post_16b_baseline.sh
```

Для полной серии из пяти прогонов убрать `RUNS=1`. Выбор сохраняется
как `SERVER_SCRIPT` в metadata и `server_script` в профиле общей сводки.
Сервер вручную поднимать не нужно: скрипт запускает и останавливает его сам.

После проверки результата полная серия запускается без переопределения `RUNS`:

```bash
./docs/performance/run_remote_post_16b_baseline.sh
```

Каждая серия сохраняется в каталоге с UTC timestamp:

```text
var/performance/raw/YYYY-MM-DD/post_index_16b/
baseline_remote_post_16b_10k_10s_port18082/YYYYMMDDTHHMMSSZ/
```

Внутри серии измеряемые прогоны разделены каталогами `run-NNN`; в
`metadata.env` и `summary.csv` запрос явно записывается как
`post_index_16b`, метод — как `POST`, размер тела — как `16`.

Сравнение последней серии **GET** с историческим GET baseline:

```bash
./docs/performance/compare_baseline.py
```

Без `--baseline` скрипт всегда использует исторический **GET** baseline,
даже если последняя серия была POST. Текущий отчёт выбирается как самый
свежий `combined-summary.json` среди всех сценариев.

Для сравнения последней серии **POST с телом 16 байт** с POST-серией
от 2026-10-22 на `pmd-pims-aio` выполнить из корня проекта:

```bash
./docs/performance/compare_baseline.py --baseline \
  var/performance/raw/2026-10-22/post_index_16b/baseline_remote_post_16b_10k_10s_port18082/20261022T061048Z/combined-summary.json
```

Эта команда предполагает, что самая свежая серия — нужный POST 16 B.
Проверить строки `BASELINE`, `CURRENT` и сообщения о совместимости профилей.
Для другого размера тела нужен baseline того же размера. Сырые отчёты
хранятся только на машине замера: указанного файла может не быть локально.

Другой current-отчёт или baseline можно указать явно:

```bash
./docs/performance/compare_baseline.py path/to/combined-summary.json \
  --baseline path/to/baseline.json
```

Отчёт показывает абсолютную и процентную дельту, а также проверяет
поля профиля. Исторические цифры 2026-10-06 были опубликованы с точностью
`0.001 ms`, поэтому процентные дельты к ним являются приближёнными.

Проверка POST после исправления области действия `Content-Length` записана в
[post-validation-2026-10-06.md](post-validation-2026-10-06.md).

### POST: зависимость latency от размера тела

Регрессионная матрица проверяет один фактор — размер фиксированного POST-тела:

```text
16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192,
16384, 32768, 65536 bytes
```

Для каждого размера выполняются три независимых прогона по `1 s` при
`1000 requests/s`. Все индивидуальные latency сохраняются; фактическое
`sample_n` берётся из `samples.csv`, без усечения до общего размера и без
подмены сырых данных средними.

Один размер:

```bash
./docs/performance/run_remote_post_body_baseline.sh 1024
```

Вся матрица:

```bash
./docs/performance/run_remote_post_body_matrix.sh
```

Размеры запускаются не по возрастанию, чтобы изменение тела не совпало с
дрейфом машины во времени. Перед первым измерением и между сериями обязателен
TCP cooldown. Storm останавливается вручную до запуска матрицы.

Локальный кандидат на профиль регрессии GET после калибровки 2026-10-06:

```bash
PROFILE=baseline_local_get_2k_10s
RATE=2000/s
DURATION=10s
RUNS=5
WARMUP_DURATION=5s
WORKERS=1
CONNECTIONS=10
KEEPALIVE=false
HTTP2=false
SERVER_CPU=1
VEGETA_CPUS=2,3,6,7
```

Перед каждым прогоном обязателен TCP cooldown до фонового уровня `TIME_WAIT`.
Нагрузка выбрана как консервативная точка: одиночная калибровочная ступень
`2000 RPS` прошла без массового роста latency tail, а при `2250 RPS` он уже
появился. Серия из пяти прогонов затем показала, что рабочая машина не обеспечивает
изоляцию от остальных пользовательских процессов: пятый прогон получил сильный
внешний хвост. До повторения на выделенной машине профиль остаётся кандидатом, а
не сертифицированным baseline. Калибровка и ограничения описаны в
[calibration-2026-10-06.md](calibration-2026-10-06.md).

Первоначальный кандидат `baseline_1k_rps_30s`:

```bash
RATE=1000/s
DURATION=30s
RUNS=5
WARMUP_DURATION=5s
WORKERS=10
CONNECTIONS=10000
```

оказался непригоден для локальной рабочей машины: `workers=10` и
`connections=10000` не были получены калибровкой, а совместный запуск генератора и
сервера перегрузил машину. Этот профиль не является нормативным и не должен
повторяться автоматически.

Выбранный профиль нельзя менять между сравниваемыми версиями.
Другая интенсивность, длительность, affinity, число workers или connections
образуют другой именованный профиль.

Локальный GET-профиль задаёт около 20 000 запросов на прогон и около 100 000 на
серию. Фактическое `sample_n` обязательно записывается из `samples.csv`, а не
вычисляется как `rate × duration`: генератор или сервер могут не выдержать
заданную интенсивность.

Для текущей альфы:

```bash
KEEPALIVE=false
HTTP2=false
```

Keep-alive пока не поддерживается сервером, поэтому изменение этого флага создаёт другой эксперимент.

Характеристики локальной испытательной машины и рекомендуемая CPU affinity
зафиксированы в [machines/thinkpad-p51.md](machines/thinkpad-p51.md).

## Процедура одного эксперимента

1. Зафиксировать commit или tag исследуемой версии и убедиться, что рабочее дерево не содержит относящихся к серверу изменений.
2. Зафиксировать машину, ОС, Python, Vegeta, параметры ядра и лимит файловых дескрипторов.
3. Запустить сервер обычным способом и не менять его конфигурацию между сравниваемыми сериями.
4. Выполнить короткий функциональный запрос и подтвердить ожидаемый HTTP-статус.
5. Выполнить warm-up с тем же request template; результат warm-up не включать в выборку.
6. Провести `RUNS` независимых прогонов. Каждый прогон складывать в новый `run-NNN`.
7. Сохранить `results.gob`, затем получить из него `samples.csv` и `report.json`.
8. Записать фактическое число наблюдений, mean, sample standard deviation и latency percentiles в локальный `summary.csv`.
9. Между сравниваемыми версиями менять только исследуемый фактор. Для первого эксперимента это механизм route hashing.

Для локальных измерений используется отдельный запускатель с каноническими
маршрутами `GET`, `POST` и `PUT /index.html`:

```bash
taskset -c 0 python3 run_performance_server.py
```

Он передаёт таблицу тестовых маршрутов существующему epoll-циклу и не меняет
маршруты обычного `run_server_epoll.py`.

## Команда Vegeta

Для каждого запроса используется отдельный targets-файл и, при наличии тела, отдельный body-файл:

```bash
REQUEST_ID=post_index_16b
DATE_UTC=$(date -u +%F)
RUN_ID=run-001
RUN_DIR="var/performance/raw/$DATE_UTC/$REQUEST_ID/$RUN_ID"
mkdir -p "$RUN_DIR"

vegeta attack \
  -name="$REQUEST_ID" \
  -targets="docs/performance/requests/$REQUEST_ID.targets" \
  -body="docs/performance/requests/bodies/body-16b.txt" \
  -header="Content-Type: application/octet-stream" \
  -rate="$RATE" \
  -duration="$DURATION" \
  -workers="$WORKERS" \
  -connections="$CONNECTIONS" \
  -keepalive=false \
  -http2=false \
  -output="$RUN_DIR/results.gob"

vegeta encode -to=csv -output="$RUN_DIR/samples.csv" "$RUN_DIR/results.gob"
vegeta report -type=json -output="$RUN_DIR/report.json" "$RUN_DIR/results.gob"
```

Для GET параметр `-body` не передаётся. Для PUT выирается `body-1k.txt` или `body-5k.txt` согласно `request_id`. `BASE_URL` в канонических targets-файлах намеренно зафиксирован как `http://127.0.0.1:18082`; другой host/port должен быть отражён как отдельная конфигурация эксперимента.

Фактический объём выборки:

```bash
wc -l < "$RUN_DIR/samples.csv"
```

Mean и выборочное стандартное отклонение latency считаются непосредственно по третьей колонке без загрузки всей выборки в память:

```bash
awk -F, '
{
  x = $3
  n += 1
  delta = x - mean
  mean += delta / n
  m2 += delta * (x - mean)
}
END {
  if (n > 1) printf "sample_n=%d mean_ns=%.6f stddev_ns=%.6f\n", n, mean, sqrt(m2 / (n - 1))
  else       printf "sample_n=%d mean_ns=%.6f stddev_ns=NA\n", n, mean
}' "$RUN_DIR/samples.csv"
```

Percentiles для `summary.csv` считаются из сырой выборки методом nearest-rank: после сортировки берётся элемент с номером `ceil(p × n)`. Throughput берётся из `report.json`. Агрегаты Vegeta используются как контроль, а не как замена `samples.csv`.

## Правила сравнения

- Не объединять warm-up и измеряемые запросы.
- Не объединять разные `request_id`, машины, режимы keep-alive или уровни нагрузки.
- Не ограничиваться одним средним: хранить stddev, хвосты и сырые наблюдения.
- Не сравнивать прогоны с разными кодами ответа как производительность одной операции.
- Не удалять неудачные серии молча; помечать их `valid=false` и указывать причину.
- Baseline собственного streaming hash снимается на теге `v0.1.0-alpha.1` до изменения hashing.

## TCP cooldown между локальными прогонами

Текущая альфа закрывает соединение после каждого ответа, а Vegeta запускается с
`keepalive=false`. Поэтому каждый запрос создаёт отдельное TCP-соединение. Сторона,
активно закрывшая его, временно сохраняет запись `TIME_WAIT`, чтобы запоздавшие
сегменты старого соединения не попали в новое соединение с той же четвёркой
адресов и портов.

На loopback клиент и сервер используют один сетевой стек и ограниченный диапазон
локальных портов. Большое число `TIME_WAIT` после интенсивной ступени способно
исказить следующий прогон, хотя само по себе не является утечкой Sclerotix.

Перед каждым измеряемым прогоном:

```bash
ss -s
```

Следующую ступень не запускать, пока число `TIME_WAIT` не вернулось примерно к
зафиксированному перед серией фоновому уровню. Фактическое значение до старта
записывать в metadata. Прогон, начатый поверх большого хвоста предыдущей ступени,
считать невалидным и сохранять как диагностический.
