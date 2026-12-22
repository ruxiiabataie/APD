#include "job_input.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

int job_input_open(JobInput *input, const char *path)
{
    if (input == NULL || path == NULL) {
        return -1;
    }
    input->file = fopen(path, "r");
    input->next_job_id = 1;
    return input->file == NULL ? -1 : 0;
}

static int parse_number(const char *text, uint64_t *number)
{
    if (text[0] == '-') {
        return -1;
    }
    errno = 0;
    char *end = NULL;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || value == 0) {
        return -1;
    }
    *number = (uint64_t)value;
    return 0;
}

int job_input_next(JobInput *input, Job *job)
{
    if (input == NULL || input->file == NULL || job == NULL) {
        return -1;
    }

    char line[256];
    while (fgets(line, sizeof(line), input->file) != NULL) {
        size_t line_length = strlen(line);
        if (line_length > 0 && line[line_length - 1] != '\n' &&
            !feof(input->file)) {
            return -1;
        }

        char command[32];
        char argument[128];
        char extra;
        int fields = sscanf(line, " %31s %127s %c", command, argument, &extra);
        if (fields == EOF || fields == 0) {
            continue;
        }
        if (fields != 2 || input->next_job_id == 0) {
            return -1;
        }

        job->job_id = input->next_job_id++;
        job->number = 0;
        job->text[0] = '\0';
        if (strcmp(command, "PRIMES") == 0) {
            job->type = JOB_PRIMES;
            if (parse_number(argument, &job->number) != 0) {
                return -1;
            }
        } else if (strcmp(command, "PRIMEDIVISORS") == 0) {
            job->type = JOB_PRIMEDIVISORS;
            if (parse_number(argument, &job->number) != 0) {
                return -1;
            }
        } else if (strcmp(command, "ANAGRAMS") == 0) {
            size_t argument_length = strlen(argument);
            if (argument_length == 0 || argument_length > 8) {
                return -1;
            }
            job->type = JOB_ANAGRAMS;
            memcpy(job->text, argument, argument_length + 1);
        } else {
            return -1;
        }
        return 1;
    }

    return ferror(input->file) ? -1 : 0;
}

void job_input_close(JobInput *input)
{
    if (input != NULL && input->file != NULL) {
        fclose(input->file);
        input->file = NULL;
    }
}
