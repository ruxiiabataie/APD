#ifndef JOB_EXECUTOR_H
#define JOB_EXECUTOR_H

#include "job.h"

#include <stdint.h>

int job_executor_execute(const Job *job, char **result_data,
                         uint64_t *result_size);

#endif
