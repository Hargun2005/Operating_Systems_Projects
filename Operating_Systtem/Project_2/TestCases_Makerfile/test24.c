

/*
 * test10.c — Many small tasks on a CONCURRENT queue (stress test)
 *
 * Dispatches 100 short tasks. Tests that:
 *   - All tasks complete (no deadlock or lost tasks)
 *   - dispatch_queue_wait returns correctly after all 100 tasks
 *   - No memory errors (run with valgrind if available)
 */
#include "dispatchQueue.h"
#include <stdio.h>
#include <stdlib.h>
 
volatile int completed = 0;
pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
 
void small_task(void *arg) {
    pthread_mutex_lock(&count_mutex);
    completed++;
    pthread_mutex_unlock(&count_mutex);
}
 
int main(void) {
    dispatch_queue_t *q = dispatch_queue_create(CONCURRENT);
    char names[100][8];
 
    for (int i = 0; i < 100; i++) {
        snprintf(names[i], sizeof(names[i]), "t%d", i);
        dispatch_async(q, task_create(small_task, NULL, names[i]));
    }
 
    dispatch_queue_wait(q);
    printf("Completed: %d / 100\n", completed);
    printf("Result: %s\n", completed == 100 ? "PASS" : "FAIL");
 
    dispatch_queue_destroy(q);
    return (completed == 100) ? EXIT_SUCCESS : EXIT_FAILURE;
}