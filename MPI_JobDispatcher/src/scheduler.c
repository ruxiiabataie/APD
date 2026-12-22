#include "scheduler.h"

#include <stdlib.h>

int scheduler_initialize(Scheduler *scheduler, int process_count)
{
    if (scheduler == NULL || process_count < 2) {
        return -1;
    }

    scheduler->workers = calloc((size_t)process_count,
                                sizeof(*scheduler->workers));
    if (scheduler->workers == NULL) {
        scheduler->process_count = 0;
        return -1;
    }
    scheduler->process_count = process_count;
    for (int rank = 1; rank < process_count; ++rank) {
        scheduler->workers[rank].status = WORKER_FREE;
    }
    return 0;
}

void scheduler_destroy(Scheduler *scheduler)
{
    if (scheduler != NULL) {
        free(scheduler->workers);
        scheduler->workers = NULL;
        scheduler->process_count = 0;
    }
}

int scheduler_find_free_worker(const Scheduler *scheduler)
{
    if (scheduler == NULL || scheduler->workers == NULL) {
        return -1;
    }
    for (int rank = 1; rank < scheduler->process_count; ++rank) {
        if (scheduler->workers[rank].status == WORKER_FREE) {
            return rank;
        }
    }
    return -1;
}

int scheduler_assign_job(Scheduler *scheduler, int worker_rank,
                         uint64_t job_id)
{
    if (scheduler == NULL || scheduler->workers == NULL || job_id == 0 ||
        worker_rank < 1 || worker_rank >= scheduler->process_count ||
        scheduler->workers[worker_rank].status != WORKER_FREE) {
        return -1;
    }

    scheduler->workers[worker_rank].status = WORKER_BUSY;
    scheduler->workers[worker_rank].active_job_id = job_id;
    return 0;
}

int scheduler_complete_job(Scheduler *scheduler, int worker_rank,
                           uint64_t job_id)
{
    if (scheduler == NULL || scheduler->workers == NULL ||
        worker_rank < 1 || worker_rank >= scheduler->process_count ||
        scheduler->workers[worker_rank].status != WORKER_BUSY ||
        scheduler->workers[worker_rank].active_job_id != job_id) {
        return -1;
    }

    scheduler->workers[worker_rank].status = WORKER_FREE;
    scheduler->workers[worker_rank].active_job_id = 0;
    return 0;
}

int scheduler_get_active_job(const Scheduler *scheduler, int worker_rank,
                             uint64_t *job_id)
{
    if (scheduler == NULL || scheduler->workers == NULL || job_id == NULL ||
        worker_rank < 1 || worker_rank >= scheduler->process_count ||
        scheduler->workers[worker_rank].status != WORKER_BUSY) {
        return -1;
    }

    *job_id = scheduler->workers[worker_rank].active_job_id;
    return 0;
}

int scheduler_busy_worker_count(const Scheduler *scheduler)
{
    if (scheduler == NULL || scheduler->workers == NULL) {
        return -1;
    }

    int busy_count = 0;
    for (int rank = 1; rank < scheduler->process_count; ++rank) {
        if (scheduler->workers[rank].status == WORKER_BUSY) {
            ++busy_count;
        }
    }
    return busy_count;
}
