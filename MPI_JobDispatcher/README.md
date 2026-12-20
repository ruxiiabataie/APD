# MPI Job Dispatcher

An academic project for the Advanced Parallel Programming course. It simulates a small server cluster: one MPI process dispatches client jobs to worker processes, collects their results, writes per-client result files, and records timing information.

## Objectives

- Practice MPI point-to-point communication and a master-slave design in C.
- Schedule independent jobs dynamically as workers become available.
- Compare serial and MPI execution on a workload of commands.
- Keep the required implementation understandable and extensible. Matrix operations are a later optional extension.

## Technologies

- C
- MPI, built with `mpicc` and run with `mpiexec`
- Make

## Functionality

The mandatory commands are `PRIMES N`, `PRIMEDIVISORS N`, and `ANAGRAMS name`. A command file can also contain `WAIT seconds` lines, which delay reading the next request. The dispatcher writes one result file per client and a log containing the reception, dispatch, and completion times. The application must run with processes on one machine or distributed across multiple machines. See [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) for exact assignment requirements and open questions.

Optional functionality is `MATRIXADD` and `MATRIXMULT`. Large operations would use groups of workers. This is out of scope until all mandatory functionality is complete.

## High-level operation

All MPI processes run the same program (SPMD). Rank 0 reads the command file and acts as dispatcher. Ranks 1 through P−1 wait for jobs and execute them. The dispatcher sends each new job to the first free worker. If all workers are busy, it receives a result from whichever worker finishes first, then reuses that worker. It writes results and logs centrally. The dispatcher also processes worker results during `WAIT` intervals without reading the next request early.

The message types, tags, payloads, and shutdown flow are planned in [docs/COMMUNICATION_PROTOCOL.md](docs/COMMUNICATION_PROTOCOL.md). The design and example flow are in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Planned repository structure

```text
MPI_JobDispatcher/
├── src/
│   ├── main.c
│   ├── dispatcher.c
│   ├── worker.c
│   ├── scheduler.c
│   ├── commands.c
│   ├── algorithms.c
│   ├── results.c
│   └── logger.c
├── include/
│   ├── common.h
│   └── dispatcher.h, worker.h, scheduler.h, commands.h,
│       algorithms.h, results.h, logger.h
├── docs/
│   ├── REQUIREMENTS.md
│   ├── ARCHITECTURE.md
│   ├── COMMUNICATION_PROTOCOL.md
│   └── IMPLEMENTATION_PLAN.md
├── tests/
├── input/
├── output/       # generated client results
├── logs/         # generated run logs
├── benchmarks/   # benchmark inputs/scripts; generated results ignored
├── Makefile
└── README.md
```

The module responsibilities and dependencies will be refined as each stage is implemented. `documentation/` contains private course material and is deliberately excluded from Git; the project documentation in `docs/` is intended to be version-controlled.

## Learning and project status

Read the documentation in this order: this overview, [requirements](docs/REQUIREMENTS.md), [architecture](docs/ARCHITECTURE.md), [communication protocol](docs/COMMUNICATION_PROTOCOL.md), then the [implementation plan](docs/IMPLEMENTATION_PLAN.md). Design choices that the assignment does not settle are explicitly marked for confirmation; none should be treated as official requirements.

Day 1 is documentation and architecture. Day 2 must wait for explicit user approval. No application code is implemented yet.
