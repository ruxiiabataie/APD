#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

typedef enum {
    WORKER_FREE,
    WORKER_BUSY
} WorkerStatus;

typedef struct {
    WorkerStatus status;
    uint64_t active_job_id;
} WorkerState;

typedef struct {
    int process_count;
    WorkerState *workers;
} Scheduler;

int scheduler_initialize(Scheduler *scheduler, int process_count);
void scheduler_destroy(Scheduler *scheduler);
int scheduler_find_free_worker(const Scheduler *scheduler);
int scheduler_assign_job(Scheduler *scheduler, int worker_rank,
                         uint64_t job_id);
int scheduler_complete_job(Scheduler *scheduler, int worker_rank,
                           uint64_t job_id);
int scheduler_get_active_job(const Scheduler *scheduler, int worker_rank,
                             uint64_t *job_id);
int scheduler_busy_worker_count(const Scheduler *scheduler);

#endif
