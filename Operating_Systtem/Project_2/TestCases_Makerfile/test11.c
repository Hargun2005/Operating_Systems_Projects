// mixed async + sync test checks whether dispatch_sync() blocks only until its own task finishes
//dispatch_async() does not block
//serial queue still preserves order
// queues do not interfere with each other

#include "dispatchQueue.h"
#include <stdio.h>
#include <unistd.h>

void print_task(void *p) {
    printf("%s\n", (char *)p);
}

int main() {
    dispatch_queue_t *serial = dispatch_queue_create(SERIAL);
    dispatch_queue_t *concurrent = dispatch_queue_create(CONCURRENT);

    dispatch_async(serial, task_create(print_task, "serial async A", "A"));
    dispatch_sync(serial, task_create(print_task, "serial sync B", "B"));
    dispatch_async(serial, task_create(print_task, "serial async C", "C"));

    dispatch_async(concurrent, task_create(print_task, "concurrent async A", "CA"));
    dispatch_sync(concurrent, task_create(print_task, "concurrent sync B", "CB"));
    dispatch_async(concurrent, task_create(print_task, "concurrent async C", "CC"));

    dispatch_queue_wait(serial);
    dispatch_queue_wait(concurrent);

    dispatch_queue_destroy(serial);
    dispatch_queue_destroy(concurrent);

    printf("done\n");
}