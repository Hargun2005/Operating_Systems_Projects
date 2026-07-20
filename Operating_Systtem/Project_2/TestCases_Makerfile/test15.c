//create->dispatch->wait->dispatch again->destroy
#include "dispatchQueue.h"
#include <stdio.h>

void print_task(void *p) {
    printf("%s\n", (char *)p);
}

int main() {
    dispatch_queue_t *q = dispatch_queue_create(CONCURRENT);

    dispatch_sync(q, task_create(print_task, "first task", "first"));

    dispatch_queue_wait(q);

    dispatch_async(q, task_create(print_task, "second task should be ignored", "second"));

    dispatch_queue_destroy(q);

    printf("done\n");

    return 0;
}