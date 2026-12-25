#include "dispatcher.h"

#include "job.h"
#include "job_input.h"
#include "mpi_protocol.h"
#include "scheduler.h"

#include <mpi.h>

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>

typedef struct {
    uint64_t job_id;
    char client_id[32];
    int active;
} ActiveJob;

static ActiveJob *active_jobs;

typedef struct ClientFile {
    char client_id[32];
    struct ClientFile *next;
} ClientFile;

static ClientFile *initialized_clients;

static int log_event(FILE **log_file, int *failed, const char *event,
                     uint64_t job_id, const char *client_id, int worker_rank)
{
    if (*log_file == NULL) return -1;

    struct timespec timestamp;
    struct tm local_time;
    char time_text[32];
    if (clock_gettime(CLOCK_REALTIME, &timestamp) != 0 ||
        localtime_r(&timestamp.tv_sec, &local_time) == NULL ||
        strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S", &local_time) == 0) {
        fprintf(stderr, "Could not create timestamp for dispatcher log.\n");
        *failed = 1;
        fclose(*log_file);
        *log_file = NULL;
        return -1;
    }

    int result = fprintf(*log_file, "%s.%03ld | %s | %" PRIu64 " | %s | ",
                         time_text, timestamp.tv_nsec / 1000000L, event,
                         job_id, client_id);
    if (result >= 0) {
        result = worker_rank < 0 ? fprintf(*log_file, "-\n") :
            fprintf(*log_file, "%d\n", worker_rank);
    }
    if (result < 0 || fflush(*log_file) != 0) {
        fprintf(stderr, "Could not write dispatcher log.\n");
        *failed = 1;
        fclose(*log_file);
        *log_file = NULL;
        return -1;
    }
    return 0;
}

static int write_client_result(const char *client_id, const char *result_data,
                               size_t result_size)
{
    ClientFile *entry = initialized_clients;
    while (entry != NULL && strcmp(entry->client_id, client_id) != 0) {
        entry = entry->next;
    }

    char path[64];
    int path_length = snprintf(path, sizeof(path), "output/%s.out", client_id);
    if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
        fprintf(stderr, "Could not create result path for client %s.\n", client_id);
        return -1;
    }

    ClientFile *new_entry = NULL;
    if (entry == NULL) {
        new_entry = malloc(sizeof(*new_entry));
        if (new_entry == NULL) {
            fprintf(stderr, "Could not track result file for client %s.\n", client_id);
            return -1;
        }
        memcpy(new_entry->client_id, client_id, strlen(client_id) + 1);
    }

    FILE *file = fopen(path, entry == NULL ? "w" : "a");
    if (file == NULL) {
        fprintf(stderr, "Could not open result file %s: %s\n", path, strerror(errno));
        free(new_entry);
        return -1;
    }
    if (new_entry != NULL) {
        new_entry->next = initialized_clients;
        initialized_clients = new_entry;
    }

    int failed = fwrite(result_data, 1, result_size, file) != result_size;
    if (result_size > 0 && result_data[result_size - 1] != '\n') {
        if (fputc('\n', file) == EOF) failed = 1;
    }
    if (fclose(file) != 0) failed = 1;
    if (failed) {
        fprintf(stderr, "Could not write result file %s.\n", path);
        return -1;
    }
    return 0;
}

static void clear_client_files(void)
{
    while (initialized_clients != NULL) {
        ClientFile *entry = initialized_clients;
        initialized_clients = entry->next;
        free(entry);
    }
}

static void stop_workers(int process_count)
{
    for (int rank = 1; rank < process_count; ++rank) {
        MPI_Send(NULL, 0, MPI_UINT64_T, rank, TAG_WORKER_TERMINATE,
                 MPI_COMM_WORLD);
    }
}

static int dispatch_job(Scheduler *scheduler, int worker_rank,
                        const Job *job, FILE **log_file, int *failed)
{
    uint64_t header[4] = {
        job->job_id,
        (uint64_t)job->type,
        job->number,
        job->type == JOB_ANAGRAMS ? (uint64_t)strlen(job->text) + 1 : 0
    };

    if (scheduler_assign_job(scheduler, worker_rank, job->job_id) != 0) {
        return -1;
    }
    active_jobs[worker_rank].job_id = job->job_id;
    memcpy(active_jobs[worker_rank].client_id, job->client_id, sizeof(job->client_id));
    active_jobs[worker_rank].active = 1;
    MPI_Send(header, 4, MPI_UINT64_T, worker_rank, TAG_JOB_ASSIGNMENT,
             MPI_COMM_WORLD);
    if (header[3] > 0) {
        MPI_Send(job->text, (int)header[3], MPI_CHAR, worker_rank,
                 TAG_JOB_ASSIGNMENT, MPI_COMM_WORLD);
    }
    log_event(log_file, failed, "DISPATCHED", job->job_id, job->client_id,
              worker_rank);
    printf("Assigned job %" PRIu64 " to worker %d.\n",
           job->job_id, worker_rank);
    return 0;
}

static void abort_protocol(const char *message)
{
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    fprintf(stderr, "MPI protocol error on rank %d: %s\n", rank, message);
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    exit(EXIT_FAILURE);
}

static int receive_result(Scheduler *scheduler, FILE **log_file, int *failed)
{
    uint64_t header[2];
    MPI_Status status;
    MPI_Recv(header, 2, MPI_UINT64_T, MPI_ANY_SOURCE, TAG_RESULT_HEADER,
             MPI_COMM_WORLD, &status);

    int worker_rank = status.MPI_SOURCE;
    uint64_t expected_job_id;
    if (scheduler_get_active_job(scheduler, worker_rank, &expected_job_id) != 0 ||
        !active_jobs[worker_rank].active || active_jobs[worker_rank].job_id != expected_job_id ||
        header[1] == 0 || header[1] > MAX_ANAGRAM_RESULT_SIZE) {
        abort_protocol("result came from an invalid worker or had an invalid size");
    }

    char *result_data = malloc((size_t)header[1]);
    if (result_data == NULL) {
        abort_protocol("could not allocate the result payload buffer");
    }
    MPI_Status payload_status;
    MPI_Recv(result_data, (int)header[1], MPI_CHAR, worker_rank,
             TAG_RESULT_PAYLOAD, MPI_COMM_WORLD, &payload_status);
    int received_size;
    MPI_Get_count(&payload_status, MPI_CHAR, &received_size);

    if (header[0] != expected_job_id ||
        received_size != (int)header[1] ||
        result_data[header[1] - 1] != '\0') {
        free(result_data);
        abort_protocol("result job ID or null terminator did not match");
    }
    log_event(log_file, failed, "COMPLETED", header[0],
              active_jobs[worker_rank].client_id, worker_rank);
    if (write_client_result(active_jobs[worker_rank].client_id, result_data,
                            (size_t)header[1] - 1) != 0) {
        *failed = 1;
    }
    if (scheduler_complete_job(scheduler, worker_rank, header[0]) != 0) {
        free(result_data);
        abort_protocol("worker state could not be completed");
    }
    printf("Client %s result received.\n", active_jobs[worker_rank].client_id);
    memset(&active_jobs[worker_rank], 0, sizeof(active_jobs[worker_rank]));

    printf("Completed job %" PRIu64 " on worker %d:\n%s",
           header[0], worker_rank, result_data);
    if (header[1] == 1 || result_data[header[1] - 2] != '\n') {
        putchar('\n');
    }
    free(result_data);
    return 0;
}

static void receive_available_results(Scheduler *scheduler, FILE **log_file,
                                      int *failed)
{
    int available = 0;
    MPI_Status status;
    do {
        MPI_Iprobe(MPI_ANY_SOURCE, TAG_RESULT_HEADER, MPI_COMM_WORLD, &available, &status);
        if (available) receive_result(scheduler, log_file, failed);
    } while (available);
}

static void wait_with_result_progress(Scheduler *scheduler, unsigned int seconds,
                                      FILE **log_file, int *failed)
{
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (;;) {
        receive_available_results(scheduler, log_file, failed);
        clock_gettime(CLOCK_MONOTONIC, &now);
        int64_t seconds_elapsed = (int64_t)now.tv_sec - (int64_t)start.tv_sec;
        int64_t nanos_elapsed = (int64_t)now.tv_nsec - (int64_t)start.tv_nsec;
        uint64_t elapsed_ns = (uint64_t)(seconds_elapsed * 1000000000LL + nanos_elapsed);
        uint64_t target_ns = (uint64_t)seconds * 1000000000ULL;
        if (elapsed_ns >= target_ns) break;
        struct timespec pause = {0, 10000000};
        nanosleep(&pause, NULL);
    }
}

int dispatcher_run(int process_count, int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input-file>\n", argv[0]);
        stop_workers(process_count);
        return EXIT_FAILURE;
    }

    Scheduler scheduler = {0};
    JobInput input = {0};
    int failed = 0;

    if (scheduler_initialize(&scheduler, process_count) != 0) {
        stop_workers(process_count);
        return EXIT_FAILURE;
    }
    active_jobs = calloc((size_t)process_count, sizeof(*active_jobs));
    if (active_jobs == NULL) {
        scheduler_destroy(&scheduler);
        stop_workers(process_count);
        return EXIT_FAILURE;
    }
    if (job_input_open(&input, argv[1]) != 0) {
        fprintf(stderr, "Could not open input file: %s\n", argv[1]);
        stop_workers(process_count);
        scheduler_destroy(&scheduler);
        return EXIT_FAILURE;
    }
    if (mkdir("output", 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "Could not create output directory: %s\n", strerror(errno));
        failed = 1;
    }
    FILE *log_file = NULL;
    if (mkdir("logs", 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "Could not create log directory: %s\n", strerror(errno));
        failed = 1;
    } else {
        log_file = fopen("logs/dispatcher.log", "w");
        if (log_file == NULL) {
            fprintf(stderr, "Could not open dispatcher log: %s\n", strerror(errno));
            failed = 1;
        }
    }

    Job job;
    int input_status;
    InputEvent event = {0};
    while ((input_status = job_input_next(&input, &job, &event)) > 0) {
        if (input_status == INPUT_WAIT) {
            printf("Waiting for %u seconds.\n", event.seconds);
            wait_with_result_progress(&scheduler, event.seconds, &log_file,
                                      &failed);
            continue;
        }
        log_event(&log_file, &failed, "RECEIVED", job.job_id, job.client_id, -1);
        int worker_rank = scheduler_find_free_worker(&scheduler);
        while (worker_rank == -1) {
            receive_result(&scheduler, &log_file, &failed);
            worker_rank = scheduler_find_free_worker(&scheduler);
        }
        if (dispatch_job(&scheduler, worker_rank, &job, &log_file, &failed) != 0) {
            failed = 1;
            break;
        }
    }
    if (input_status < 0) {
        fprintf(stderr, "Invalid input at line %zu in %s: %s\n", input.line_number, argv[1], event.error);
        failed = 1;
    }

    while (scheduler_busy_worker_count(&scheduler) > 0) {
        receive_result(&scheduler, &log_file, &failed);
    }
    stop_workers(process_count);
    job_input_close(&input);
    scheduler_destroy(&scheduler);
    free(active_jobs);
    active_jobs = NULL;
    clear_client_files();
    if (log_file != NULL && fclose(log_file) != 0) {
        fprintf(stderr, "Could not close dispatcher log.\n");
        failed = 1;
    }
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
