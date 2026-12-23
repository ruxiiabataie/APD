#include "job_input.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int job_input_open(JobInput *input, const char *path)
{
    if (input == NULL || path == NULL) return -1;
    input->file = fopen(path, "r");
    input->next_job_id = 1;
    input->line_number = 0;
    return input->file == NULL ? -1 : 0;
}

static int parse_uint(const char *text, uint64_t *value, int allow_zero)
{
    if (*text == '-' || *text == '\0') return -1;
    errno = 0;
    char *end = NULL;
    unsigned long long parsed = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || (!allow_zero && parsed == 0)) return -1;
    *value = (uint64_t)parsed;
    return 0;
}

int job_input_next(JobInput *input, Job *job, InputEvent *event)
{
    if (input == NULL || input->file == NULL || job == NULL || event == NULL) return INPUT_ERROR;
    char line[256];
    while (fgets(line, sizeof(line), input->file) != NULL) {
        input->line_number++;
        size_t length = strlen(line);
        if (length && line[length - 1] != '\n' && !feof(input->file)) {
            snprintf(event->error, sizeof(event->error), "line too long");
            return INPUT_ERROR;
        }
        char first[32], second[32], third[128], extra;
        int fields = sscanf(line, " %31s %31s %127s %c", first, second, third, &extra);
        if (fields == EOF || fields == 0) continue;
        if (strcmp(first, "WAIT") == 0) {
            uint64_t seconds;
            if (fields != 2 || parse_uint(second, &seconds, 1) != 0 || seconds > UINT_MAX) {
                snprintf(event->error, sizeof(event->error), "invalid WAIT value or format");
                return INPUT_ERROR;
            }
            event->seconds = (unsigned int)seconds;
            return INPUT_WAIT;
        }
        if (fields != 3 || strncmp(first, "CLI", 3) != 0 || first[3] == '\0') {
            snprintf(event->error, sizeof(event->error), "invalid client request format");
            return INPUT_ERROR;
        }
        for (const char *p = first + 3; *p; ++p) {
            if (!isdigit((unsigned char)*p)) {
                snprintf(event->error, sizeof(event->error), "invalid client ID");
                return INPUT_ERROR;
            }
        }
        if (input->next_job_id == 0) {
            snprintf(event->error, sizeof(event->error), "job ID overflow");
            return INPUT_ERROR;
        }
        memset(job, 0, sizeof(*job));
        job->job_id = input->next_job_id++;
        memcpy(job->client_id, first, strlen(first) + 1);
        if (strcmp(second, "PRIMES") == 0 || strcmp(second, "PRIMEDIVISORS") == 0) {
            job->type = strcmp(second, "PRIMES") == 0 ? JOB_PRIMES : JOB_PRIMEDIVISORS;
            if (parse_uint(third, &job->number, 0) != 0) {
                snprintf(event->error, sizeof(event->error), "invalid numeric argument");
                return INPUT_ERROR;
            }
        } else if (strcmp(second, "ANAGRAMS") == 0) {
            size_t n = strlen(third);
            if (n == 0 || n > 8) {
                snprintf(event->error, sizeof(event->error), "invalid anagram argument length");
                return INPUT_ERROR;
            }
            job->type = JOB_ANAGRAMS;
            memcpy(job->text, third, n + 1);
        } else {
            snprintf(event->error, sizeof(event->error), "unknown command");
            return INPUT_ERROR;
        }
        return INPUT_JOB;
    }
    return ferror(input->file) ? INPUT_ERROR : INPUT_END;
}

void job_input_close(JobInput *input)
{
    if (input != NULL && input->file != NULL) {
        fclose(input->file);
        input->file = NULL;
    }
}
