#include "job_executor.h"

#include "algorithms.h"
#include "mpi_protocol.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} AnagramResult;

static void append_anagram(const char *permutation, void *context)
{
    AnagramResult *result = context;
    size_t length = strlen(permutation);
    if (result->length + length + 2 > result->capacity) {
        return;
    }
    memcpy(result->data + result->length, permutation, length);
    result->length += length;
    result->data[result->length++] = '\n';
    result->data[result->length] = '\0';
}

int job_executor_execute(const Job *job, char **result_data,
                         uint64_t *result_size)
{
    if (job->type == JOB_ANAGRAMS) {
        char *data = malloc(MAX_ANAGRAM_RESULT_SIZE);
        if (data == NULL) {
            return -1;
        }
        AnagramResult result = {data, 0, MAX_ANAGRAM_RESULT_SIZE};
        data[0] = '\0';
        generate_unique_anagrams(job->text, append_anagram, &result);
        *result_data = data;
        *result_size = (uint64_t)result.length + 1;
        return 0;
    }

    char *data = malloc(32);
    if (data == NULL) {
        return -1;
    }

    int written;
    if (job->type == JOB_PRIMES) {
        uint64_t count;
        if (count_primes_up_to(job->number, &count) != 0) {
            free(data);
            return -1;
        }
        written = snprintf(data, 32, "%" PRIu64, count);
    } else if (job->type == JOB_PRIMEDIVISORS) {
        uint32_t count = count_distinct_prime_divisors(job->number);
        written = snprintf(data, 32, "%" PRIu32, count);
    } else {
        free(data);
        return -1;
    }

    if (written < 0 || written >= 32) {
        free(data);
        return -1;
    }
    *result_data = data;
    *result_size = (uint64_t)written + 1;
    return 0;
}
