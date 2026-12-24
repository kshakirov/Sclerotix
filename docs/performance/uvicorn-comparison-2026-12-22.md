# GET: Sclerotix and Uvicorn — 2026-12-22

## Runs

Both runs used `GET /index.html`, an empty response body, loopback traffic,
10 workers, 100 client connections, and `keepalive=false`.

| Server | Requested rate | Runs | Requests | Result |
|---|---:|---:|---:|---|
| Sclerotix `run_performance_server.py` | 10,000 RPS | 5 | 499,980 | 100% successful |
| Uvicorn `h11 + asyncio` | 2,000 RPS | 1 | 19,999 | 100% successful |

The successful Uvicorn trial used Python 3.12.3 and Uvicorn 0.58.0. The process
was pinned to CPU 3 and Vegeta to CPUs `4,5,10,11`.

## Latency

| Metric | Sclerotix, 10k | Uvicorn, 2k |
|---|---:|---:|
| Mean | 0.304 ms | 0.302 ms |
| P50 | 0.319 ms | 0.184 ms |
| P95 | 0.484 ms | 0.777 ms |
| P99 | 0.552 ms | 0.880 ms |
| Max | 1.636 ms | 4.117 ms |

These latency values are not an apples-to-apples comparison: the request rates
and sample counts differ, and the Uvicorn result is a single exploratory run.
The similar means do not establish similar capacity. Sclerotix sustained its
10k target; this Uvicorn trial only checked 2k.

The Uvicorn 10k attempt is invalid for latency comparison. It recorded 1,496
client-side `bind: address already in use` errors, with 97.6% successful
responses and about 5,953 requests/s throughput. This shows that the complete
10k test setup did not sustain the target; it does not isolate the server from
the load generator.

The Sclerotix GET script runs `run_performance_server.py`, not `event_pool.py`.
That distinction must be kept in mind when interpreting this result.

## Raw results

- Sclerotix 10k series: `var/performance/raw/2026-12-22/get_index_empty/baseline_remote_get_10k_10s_port18082/20261222T074414Z/`
- Uvicorn 10k failed attempt: `~/repos/sclerotix-uvicorn-benchmark/results/20261222T110047Z/h11-asyncio/`
- Uvicorn 2k successful trial: `~/repos/sclerotix-uvicorn-benchmark/results/20261222T111554Z/h11-asyncio/`

Next comparison needs a valid run at a common requested rate and matching
sample plan. Until then, the 2k Uvicorn numbers are exploratory only.
