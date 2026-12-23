#ifndef JOB_H
#define JOB_H

#include <stdint.h>

typedef enum {
    JOB_PRIMES = 1,
    JOB_PRIMEDIVISORS = 2,
    JOB_ANAGRAMS = 3
} JobType;

typedef struct {
    uint64_t job_id;
    JobType type;
    uint64_t number;
    char text[9];
    char client_id[32];
} Job;

#endif
