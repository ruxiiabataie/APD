#include "job_executor.h"
#include "job_input.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct ClientFile {
    char client_id[32];
    struct ClientFile *next;
} ClientFile;

static int write_result(ClientFile **clients, const Job *job,
                        const char *result_data, size_t result_size)
{
    ClientFile *entry = *clients;
    while (entry != NULL && strcmp(entry->client_id, job->client_id) != 0) {
        entry = entry->next;
    }

    char path[64];
    int length = snprintf(path, sizeof(path), "output/%s.out", job->client_id);
    if (length < 0 || (size_t)length >= sizeof(path)) return -1;

    ClientFile *new_entry = NULL;
    if (entry == NULL) {
        new_entry = malloc(sizeof(*new_entry));
        if (new_entry == NULL) return -1;
        memcpy(new_entry->client_id, job->client_id, strlen(job->client_id) + 1);
    }

    FILE *file = fopen(path, entry == NULL ? "w" : "a");
    if (file == NULL) {
        free(new_entry);
        return -1;
    }
    if (new_entry != NULL) {
        new_entry->next = *clients;
        *clients = new_entry;
    }

    int failed = fwrite(result_data, 1, result_size, file) != result_size;
    if (result_size > 0 && result_data[result_size - 1] != '\n' &&
        fputc('\n', file) == EOF) failed = 1;
    if (fclose(file) != 0) failed = 1;
    return failed ? -1 : 0;
}

static void free_clients(ClientFile *clients)
{
    while (clients != NULL) {
        ClientFile *entry = clients;
        clients = entry->next;
        free(entry);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input-file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    JobInput input = {0};
    if (job_input_open(&input, argv[1]) != 0) {
        fprintf(stderr, "Could not open input file: %s\n", argv[1]);
        return EXIT_FAILURE;
    }
    if (mkdir("output", 0777) != 0 && errno != EEXIST) {
        fprintf(stderr, "Could not create output directory: %s\n", strerror(errno));
        job_input_close(&input);
        return EXIT_FAILURE;
    }

    ClientFile *clients = NULL;
    Job job;
    InputEvent event = {0};
    int status;
    int failed = 0;
    while ((status = job_input_next(&input, &job, &event)) > 0) {
        if (status == INPUT_WAIT) {
            fprintf(stderr, "WAIT is not supported by the serial benchmark executor.\n");
            failed = 1;
            break;
        }
        char *result_data = NULL;
        uint64_t result_size = 0;
        if (job_executor_execute(&job, &result_data, &result_size) != 0) {
            fprintf(stderr, "Could not execute job %llu.\n",
                    (unsigned long long)job.job_id);
            failed = 1;
            break;
        }
        if (write_result(&clients, &job, result_data,
                         (size_t)result_size - 1) != 0) {
            fprintf(stderr, "Could not write result for client %s.\n", job.client_id);
            failed = 1;
        }
        free(result_data);
        if (failed) break;
    }
    if (status < 0) {
        fprintf(stderr, "Invalid input at line %zu in %s: %s\n",
                input.line_number, argv[1], event.error);
        failed = 1;
    }

    free_clients(clients);
    job_input_close(&input);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
