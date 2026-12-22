#include "scheduler.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    Scheduler scheduler = {0};
    if (scheduler_initialize(&scheduler, 4) != 0) {
        return EXIT_FAILURE;
    }

    if (scheduler_find_free_worker(&scheduler) != 1 ||
        scheduler_assign_job(&scheduler, 1, 101) != 0 ||
        scheduler_find_free_worker(&scheduler) != 2 ||
        scheduler_assign_job(&scheduler, 2, 102) != 0 ||
        scheduler_find_free_worker(&scheduler) != 3 ||
        scheduler_assign_job(&scheduler, 3, 103) != 0 ||
        scheduler_find_free_worker(&scheduler) != -1) {
        scheduler_destroy(&scheduler);
        return EXIT_FAILURE;
    }

    uint64_t active_job_id = 0;
    if (scheduler_get_active_job(&scheduler, 2, &active_job_id) != 0 ||
        active_job_id != 102 ||
        scheduler_complete_job(&scheduler, 2, 999) == 0 ||
        scheduler_complete_job(&scheduler, 2, 102) != 0 ||
        scheduler_find_free_worker(&scheduler) != 2 ||
        scheduler_assign_job(&scheduler, 2, 104) != 0 ||
        scheduler_assign_job(&scheduler, 2, 105) == 0 ||
        scheduler_complete_job(&scheduler, 0, 101) == 0 ||
        scheduler_busy_worker_count(&scheduler) != 3) {
        scheduler_destroy(&scheduler);
        return EXIT_FAILURE;
    }

    scheduler_destroy(&scheduler);
    puts("All scheduler tests passed.");
    return EXIT_SUCCESS;
}
