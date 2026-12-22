#include "dispatcher.h"
#include "worker.h"

#include <mpi.h>

#include <stdio.h>
#include <stdlib.h>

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

    int exit_status = EXIT_SUCCESS;
    if (rank == 0) {
        exit_status = dispatcher_run(process_count, argc, argv);
    } else {
        worker_run();
    }

    MPI_Finalize();
    return exit_status;
}
