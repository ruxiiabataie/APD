#ifndef JOB_INPUT_H
#define JOB_INPUT_H

#include "job.h"

#include <stdio.h>

typedef struct {
    FILE *file;
    uint64_t next_job_id;
    size_t line_number;
} JobInput;

typedef enum { INPUT_ERROR = -1, INPUT_END = 0, INPUT_JOB = 1, INPUT_WAIT = 2 } InputStatus;

typedef struct {
    unsigned int seconds;
    char error[128];
} InputEvent;

int job_input_open(JobInput *input, const char *path);
int job_input_next(JobInput *input, Job *job, InputEvent *event);
void job_input_close(JobInput *input);

#endif
