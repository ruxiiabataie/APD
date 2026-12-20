#include <stdio.h>
#include <stdlib.h>

#include <mpi.h>

int main(int argc, char **argv)
{
    int rank;
    int process_count;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    if (process_count < 2) {
        if (rank == 0) {
            fprintf(stderr,
                    "Error: dispatcher requires at least 2 MPI processes "
                    "(1 dispatcher and at least 1 worker); received %d.\n",
                    process_count);
        }

        MPI_Finalize();
        return EXIT_FAILURE;
    }

    if (rank == 0) {
        printf("Process rank %d of %d: dispatcher.\n", rank, process_count);
    } else {
        printf("Process rank %d of %d: worker.\n", rank, process_count);
    }
    fflush(stdout);

    MPI_Finalize();
    return EXIT_SUCCESS;
}
