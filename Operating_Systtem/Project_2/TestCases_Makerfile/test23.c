
/*
 * test8.c — Mix of sync and async on the same queue
 *
 * Dispatches several async tasks then a sync task.
 * The sync call must not return until its task runs; tasks dispatched
 * before it must also have run by that point (FIFO order).
 *
 * Expected: counter == 3000000000 when sync returns, because the sync
 * task is the 4th (and last) in the SERIAL queue.
 */
#include "dispatchQueue.h"
#include <stdio.h>
#include <stdlib.h>
 
volatile long counter = 0;
 
void add_billion(void *arg) {
    for (long i = 0; i < 1000000000; i++) counter++;
    printf("task %s done, counter=%ld\n", (char*)arg, counter);
}
 
int main(void) {
    dispatch_queue_t *sq = dispatch_queue_create(SERIAL);
 
    char n1[]="A", n2[]="B", n3[]="C", n4[]="SYNC";
    dispatch_async(sq, task_create(add_billion, (void*)n1, n1));
    dispatch_async(sq, task_create(add_billion, (void*)n2, n2));
    dispatch_async(sq, task_create(add_billion, (void*)n3, n3));
 
    /* sync task is 4th — when it returns, the first 3 must be done too */
    task_t *sync_t = task_create(add_billion, (void*)n4, n4);
    dispatch_sync(sq, sync_t);
 
    printf("After sync: counter = %ld (expected 4000000000)\n", counter);
    int ok = (counter == 4000000000L);
    printf("Result: %s\n", ok ? "PASS" : "FAIL");
 
    dispatch_queue_destroy(sq);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}