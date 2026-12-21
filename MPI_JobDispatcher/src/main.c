#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mpi.h>

enum {
    TAG_DISPATCHER_MESSAGE = 10,
    TAG_WORKER_ACKNOWLEDGMENT = 20,
    MESSAGE_SIZE = 128
};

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
        for (int worker_rank = 1; worker_rank < process_count; ++worker_rank) {
            char message[MESSAGE_SIZE];

            snprintf(message, sizeof(message),
                     "Hello worker %d: dispatcher is ready.", worker_rank);
            MPI_Send(message, (int)(strlen(message) + 1), MPI_CHAR, worker_rank,
                     TAG_DISPATCHER_MESSAGE, MPI_COMM_WORLD);
            printf("Dispatcher sent a message to worker %d.\n", worker_rank);
        }

        for (int i = 1; i < process_count; ++i) {
            char acknowledgment[MESSAGE_SIZE];
            MPI_Status status;

            MPI_Recv(acknowledgment, (int)sizeof(acknowledgment), MPI_CHAR,
                     MPI_ANY_SOURCE, TAG_WORKER_ACKNOWLEDGMENT,
                     MPI_COMM_WORLD, &status);
            acknowledgment[MESSAGE_SIZE - 1] = '\0';
            printf("Dispatcher received from worker %d: %s\n",
                   status.MPI_SOURCE, acknowledgment);
        }
    } else {
        printf("Process rank %d of %d: worker.\n", rank, process_count);
        char message[MESSAGE_SIZE];
        char acknowledgment[MESSAGE_SIZE];

        MPI_Recv(message, (int)sizeof(message), MPI_CHAR, 0,
                 TAG_DISPATCHER_MESSAGE, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        message[MESSAGE_SIZE - 1] = '\0';
        printf("Worker %d received: %s\n", rank, message);

        snprintf(acknowledgment, sizeof(acknowledgment),
                 "Acknowledgment from worker %d.", rank);
        MPI_Send(acknowledgment, (int)(strlen(acknowledgment) + 1), MPI_CHAR, 0,
                 TAG_WORKER_ACKNOWLEDGMENT, MPI_COMM_WORLD);
    }
    fflush(stdout);

    MPI_Finalize();
    return EXIT_SUCCESS;
}
