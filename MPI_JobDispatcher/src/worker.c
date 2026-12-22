#include "worker.h"

#include "job.h"
#include "job_executor.h"
#include "mpi_protocol.h"

#include <mpi.h>

#include <stdio.h>
#include <stdlib.h>

static void abort_protocol(const char *message)
{
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    fprintf(stderr, "MPI protocol error on rank %d: %s\n", rank, message);
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    exit(EXIT_FAILURE);
}

void worker_run(void)
{
    for (;;) {
        uint64_t header[4];
        MPI_Status status;
        MPI_Recv(header, 4, MPI_UINT64_T, 0, MPI_ANY_TAG, MPI_COMM_WORLD,
                 &status);
        if (status.MPI_TAG == TAG_WORKER_TERMINATE) {
            break;
        }
        if (status.MPI_TAG != TAG_JOB_ASSIGNMENT) {
            abort_protocol("worker received an unknown message tag");
        }

        if (header[3] > 9) {
            abort_protocol("job input payload is too large");
        }
        Job job = {
            .job_id = header[0],
            .type = (JobType)header[1],
            .number = header[2],
            .text = {0}
        };
        if (header[3] > 0) {
            MPI_Recv(job.text, (int)header[3], MPI_CHAR, 0,
                     TAG_JOB_ASSIGNMENT, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            if (job.text[header[3] - 1] != '\0') {
                abort_protocol("job text is not null terminated");
            }
        }

        char *result_data;
        uint64_t result_size;
        if (job_executor_execute(&job, &result_data, &result_size) != 0) {
            abort_protocol("worker could not execute a job");
        }
        uint64_t result_header[2] = {job.job_id, result_size};
        MPI_Send(result_header, 2, MPI_UINT64_T, 0, TAG_RESULT_HEADER,
                 MPI_COMM_WORLD);
        MPI_Send(result_data, (int)result_size, MPI_CHAR, 0,
                 TAG_RESULT_PAYLOAD, MPI_COMM_WORLD);
        free(result_data);
    }
}
