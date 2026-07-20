#include "dispatchQueue.h"
#include <stdio.h>

dispatch_queue_t *q;

void inner(void *p) {
    printf("inner task\n");
}

void outer(void *p) {
    printf("outer start\n");

    // DEADLOCK: sync dispatch back onto same SERIAL queue
    dispatch_sync(q, task_create(inner, NULL, "inner"));

    printf("outer end\n"); // should never print
}

int main() {
    q = dispatch_queue_create(SERIAL);

    dispatch_async(q, task_create(outer, NULL, "outer"));

    // printf("waiting...\n");

    dispatch_queue_wait(q);

    dispatch_queue_destroy(q);

    printf("done\n");

    return 0;
}