#include "dispatcher.h"
#include "mpi_protocol.h"
#include "serial_executor.h"
#include "worker.h"

#include <mpi.h>

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static void stop_workers(int process_count)
{
    for (int rank = 1; rank < process_count; ++rank) {
        MPI_Send(NULL, 0, MPI_UINT64_T, rank, TAG_WORKER_TERMINATE,
                 MPI_COMM_WORLD);
    }
}

static int clear_client_outputs(void)
{
    DIR *directory = opendir("output");
    if (directory == NULL) return errno == ENOENT ? 0 : -1;

    int failed = 0;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        size_t length = strlen(entry->d_name);
        if (strncmp(entry->d_name, "CLI", 3) == 0 && length > 7 &&
            strcmp(entry->d_name + length - 4, ".out") == 0) {
            char path[128];
            int written = snprintf(path, sizeof(path), "output/%s", entry->d_name);
            if (written < 0 || (size_t)written >= sizeof(path) || remove(path) != 0) {
                failed = 1;
            }
        }
    }
    if (closedir(directory) != 0) failed = 1;
    return failed ? -1 : 0;
}

static double elapsed_seconds(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) +
        (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

static FILE *open_timing_report(void)
{
    if (mkdir("benchmarks", 0777) != 0 && errno != EEXIST) return NULL;
    if (mkdir("benchmarks/results", 0777) != 0 && errno != EEXIST) return NULL;
    return fopen("benchmarks/results/execution_times.txt", "w");
}

int main(int argc, char **argv)
{
    int rank;
    int process_count;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    if (process_count < 2) {
        if (rank == 0) {
            fprintf(stderr, "Error: dispatcher requires at least 2 MPI processes.\n");
        }
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    if (rank == 0) {
        if (argc != 2) {
            fprintf(stderr, "Usage: %s <input-file>\n", argv[0]);
            stop_workers(process_count);
            MPI_Finalize();
            return EXIT_FAILURE;
        }
        if (remove("benchmarks/results/execution_times.txt") != 0 &&
            errno != ENOENT) {
            fprintf(stderr, "Could not clear previous timing report.\n");
            stop_workers(process_count);
            MPI_Finalize();
            return EXIT_FAILURE;
        }

        struct timespec serial_start, serial_end, parallel_start, parallel_end;
        if (clock_gettime(CLOCK_MONOTONIC, &serial_start) != 0 ||
            serial_executor_run(argv[1]) != EXIT_SUCCESS ||
            clock_gettime(CLOCK_MONOTONIC, &serial_end) != 0) {
            stop_workers(process_count);
            MPI_Finalize();
            return EXIT_FAILURE;
        }

        if (clear_client_outputs() != 0 ||
            clock_gettime(CLOCK_MONOTONIC, &parallel_start) != 0) {
            stop_workers(process_count);
            MPI_Finalize();
            return EXIT_FAILURE;
        }
        int exit_status = dispatcher_run(process_count, argc, argv);
        if (exit_status != EXIT_SUCCESS ||
            clock_gettime(CLOCK_MONOTONIC, &parallel_end) != 0) {
            MPI_Finalize();
            return EXIT_FAILURE;
        }

        double serial_seconds = elapsed_seconds(serial_start, serial_end);
        double parallel_seconds = elapsed_seconds(parallel_start, parallel_end);
        FILE *report = open_timing_report();
        if (report == NULL) {
            fprintf(stderr, "Could not open benchmarks/results/execution_times.txt.\n");
            MPI_Finalize();
            return EXIT_FAILURE;
        }
        int written = fprintf(report,
                              "Serial execution: %.4f seconds\n"
                              "Parallel execution (%d workers): %.4f seconds\n",
                              serial_seconds, process_count - 1,
                              parallel_seconds);
        int report_failed = written < 0;
        if (fclose(report) != 0) report_failed = 1;
        if (report_failed) {
            remove("benchmarks/results/execution_times.txt");
            fprintf(stderr, "Could not write timing report.\n");
            MPI_Finalize();
            return EXIT_FAILURE;
        }
    } else {
        worker_run();
    }

    MPI_Finalize();
    return EXIT_SUCCESS;
}
