#include "job_input.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_text(const char *text, int expected)
{
    char path[] = "/tmp/job-input-XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0) return 0;
    FILE *file = fdopen(fd, "w");
    if (file == NULL) return 0;
    fputs(text, file);
    fclose(file);
    JobInput input = {0};
    Job job = {0};
    InputEvent event = {0};
    int status = job_input_open(&input, path) == 0 ? job_input_next(&input, &job, &event) : INPUT_ERROR;
    int ok = status == expected;
    if (ok && expected == INPUT_JOB) ok = strcmp(job.client_id, "CLI10") == 0 && job.type == JOB_PRIMES && job.number == 20;
    if (ok && expected == INPUT_WAIT) ok = event.seconds == 0;
    job_input_close(&input);
    remove(path);
    return ok;
}

int main(void)
{
    if (!parse_text("CLI10 PRIMES 20\n", INPUT_JOB) ||
        !parse_text("WAIT 0\n", INPUT_WAIT) ||
        !parse_text("CLI PRIMES 2\n", INPUT_ERROR) ||
        !parse_text("CLI1 UNKNOWN 2\n", INPUT_ERROR) ||
        !parse_text("WAIT -1\n", INPUT_ERROR) ||
        !parse_text("CLI1 PRIMES 2 extra\n", INPUT_ERROR)) return EXIT_FAILURE;
    puts("All job input tests passed.");
    return EXIT_SUCCESS;
}
