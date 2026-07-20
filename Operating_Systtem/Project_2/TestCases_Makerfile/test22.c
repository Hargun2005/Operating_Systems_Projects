/*
 * test7.c — dispatch_sync on a SERIAL queue
 *
 * Tests that dispatch_sync works correctly on a SERIAL queue (not just
 * CONCURRENT).  The sync call must block until the task finishes, so
 * "sync done" must always appear before "after sync".
 */
#include "dispatchQueue.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
 
void slow_task(void *arg) {
    sleep(1);
    printf("sync done\n");
}
 
int main(void) {
    dispatch_queue_t *sq = dispatch_queue_create(SERIAL);
    task_t *t = task_create(slow_task, NULL, "slow");
    dispatch_sync(sq, t);
    printf("after sync\n");   /* must appear AFTER "sync done" */
    dispatch_queue_destroy(sq);
    return EXIT_SUCCESS;
}