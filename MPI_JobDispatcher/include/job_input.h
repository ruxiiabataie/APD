#ifndef JOB_INPUT_H
#define JOB_INPUT_H

#include "job.h"

#include <stdio.h>

typedef struct {
    FILE *file;
    uint64_t next_job_id;
} JobInput;

int job_input_open(JobInput *input, const char *path);
int job_input_next(JobInput *input, Job *job);
void job_input_close(JobInput *input);

#endif
