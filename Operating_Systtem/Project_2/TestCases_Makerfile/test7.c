// Multiple Queues at once

#include "dispatchQueue.h"
#include <stdio.h>

void print_task(void *p) {
    printf("%s\n", (char *)p);
}

int main() {
    dispatch_queue_t *serial = dispatch_queue_create(SERIAL);
    dispatch_queue_t *concurrent = dispatch_queue_create(CONCURRENT);

    dispatch_async(serial, task_create(print_task, "serial A", "A"));
    dispatch_async(serial, task_create(print_task, "serial B", "B"));

    dispatch_async(concurrent, task_create(print_task, "concurrent A", "CA"));
    dispatch_async(concurrent, task_create(print_task, "concurrent B", "CB"));

    dispatch_queue_wait(serial);
    dispatch_queue_wait(concurrent);

    dispatch_queue_destroy(serial);
    dispatch_queue_destroy(concurrent);

    printf("done\n");
}