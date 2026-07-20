//This checks that wait() does not block forever when no tasks were added.

#include "dispatchQueue.h"
#include <stdio.h>

int main() {
    dispatch_queue_t *q = dispatch_queue_create(CONCURRENT);

    dispatch_queue_wait(q);
    dispatch_queue_destroy(q);

    printf("done\n");
}