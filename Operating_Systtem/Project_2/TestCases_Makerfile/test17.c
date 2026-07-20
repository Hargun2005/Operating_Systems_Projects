// Very few tasks: one task

#include "dispatchQueue.h"
#include <stdio.h>

void task(void *p) {
    printf("one task\n");
}
void task2(void *p) {
    printf("two task\n");
}

int main() {
    dispatch_queue_t *q = dispatch_queue_create(SERIAL);

    dispatch_async(q, task_create(task, NULL, "one"));
    dispatch_sync(q, task_create(task2, NULL, "two"));
    dispatch_queue_wait(q);
    dispatch_sync(q, task_create(task2, NULL, "two"));
    dispatch_queue_destroy(q);

    printf("done\n");
}