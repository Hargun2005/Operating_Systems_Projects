#include "dispatchQueue.h"
#include <stdio.h>

void print_task(void *p) {
    printf("%s\n", (char *)p);
}

int main() {
    dispatch_queue_t *q1 = dispatch_queue_create(SERIAL);
    dispatch_queue_t *q2 = dispatch_queue_create(CONCURRENT);

    printf("before q1 sync\n");
    dispatch_sync(q1, task_create(print_task, "q1 sync task", "q1"));

    printf("before q2 sync\n");
    dispatch_sync(q2, task_create(print_task, "q2 sync task", "q2"));

    printf("after both sync\n");

    dispatch_queue_destroy(q1);
    dispatch_queue_destroy(q2);

    return 0;
}