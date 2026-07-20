#include "dispatchQueue.h"
#include <stdio.h>

dispatch_queue_t *q2;

void inner(void *p) {
    printf("inner task\n");
}

void outer(void *p) {
    printf("outer start\n");

    dispatch_async(q2, task_create(inner, NULL, "inner async"));
    dispatch_sync(q2, task_create(inner, NULL, "inner sync"));

    printf("outer end\n");
}

int main() {
    dispatch_queue_t *q1 = dispatch_queue_create(CONCURRENT);
    q2 = dispatch_queue_create(CONCURRENT);

    dispatch_async(q1, task_create(outer, NULL, "outer"));

    dispatch_queue_wait(q1);
    dispatch_queue_wait(q2);

    dispatch_queue_destroy(q1);
    dispatch_queue_destroy(q2);

    printf("done\n");
}