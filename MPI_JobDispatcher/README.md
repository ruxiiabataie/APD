# MPI Job Dispatcher

## Project description

A C and MPI job dispatcher that reads client requests from a command file and assigns them to worker processes.

## Architecture

All MPI processes run the same program. Rank 0 is the Dispatcher; ranks 1 through P−1 are Workers. The Dispatcher assigns each job to the lowest-ranked free Worker, receives completed results, writes per-client result files, and records job lifecycle events. During a WAIT interval, it continues processing Worker results but does not read the next request until the interval expires.

## Implemented functionality

The supported commands are `PRIMES`, `PRIMEDIVISORS`, and `ANAGRAMS`. Input files may also contain `WAIT seconds` lines. The Dispatcher validates requests, schedules jobs dynamically, writes results per client, and logs receipt, dispatch, and completion events. A separate `serial_executor` runs the supported jobs serially for comparison; it does not support WAIT.

## Project structure

```text
include/       Public module headers
src/           Dispatcher, Worker, scheduler, input, executor, and algorithms
tests/         Unit tests, MPI integration inputs, and test runner
output/        Per-client result files created at runtime
logs/          Dispatcher log created at runtime
Makefile       Build and test targets
```

## Build and run

```sh
make
make serial_executor
make test
mpirun --allow-run-as-root -np 4 ./dispatcher tests/input/jobs_mixed.txt
./serial_executor tests/input/jobs_small.txt
```

The MPI application requires at least two processes and one input-file argument. `serial_executor` takes one input-file argument and rejects WAIT events.

## Multi-machine run with Open MPI

Install the same Open MPI release on both computers. The source tree must be available at the same absolute path on both machines, and each machine must build its own `dispatcher` executable with `mpicc`. SSH must work without an interactive password or passphrase between the participating computers, as Open MPI may use a tree-based launch. Open MPI commands and libraries must be available in the remote environment, and both hostnames must resolve and be reachable over the network.

On each computer, from the project directory:

```sh
make clean
make
```

On the computer that will run rank 0, create `hosts.txt` from this example and replace the names with reachable hostnames:

```text
dispatcher-host slots=2
worker-host slots=2
```

From that computer’s project directory, launch four processes with two processes mapped to each host:

```sh
mpirun --hostfile hosts.txt --map-by ppr:2:node --rank-by node -np 4 ./dispatcher tests/input/jobs_mixed.txt
```

This mapping places rank 0 and a Worker on the first host, with Workers on the second host as well. Only rank 0 opens the input file and writes `output/CLI<n>.out` and `logs/dispatcher.log`; the Workers receive job data and return result messages through `MPI_COMM_WORLD`.

## Input and output

Each request has the form `CLI<n> COMMAND ARGUMENT`, for example `CLI0 PRIMES 100`. A delay has the form `WAIT seconds`.

Results are written to `output/CLI<n>.out`, with one file per client. The Dispatcher log is written to `logs/dispatcher.log`. Both paths are relative to the program's current working directory.

The serial-versus-MPI performance experiment used a generated 1,000-command workload. The workload and measurements are in `benchmarks/generated/jobs_4319_1000.txt` and `benchmarks/results/day9_1000_seed4319.csv`.
