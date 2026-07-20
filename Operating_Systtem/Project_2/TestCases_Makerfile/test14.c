// nested async dispatch
#include "dispatchQueue.h"
#include <stdio.h>

dispatch_queue_t *q;

void inner(void *p) {
    printf("inner async\n");
}

void outer(void *p) {
    printf("outer start\n");
    dispatch_sync(q, task_create(inner, NULL, "inner"));
    printf("outer end\n");
}

int main() {
    q = dispatch_queue_create(CONCURRENT);

    dispatch_async(q, task_create(outer, NULL, "outer"));

    dispatch_queue_wait(q);
    dispatch_queue_destroy(q);
}