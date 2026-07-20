// Very many SYNC tasks stress test

#include "dispatchQueue.h"
#include <stdio.h>
#include <pthread.h>

#define N 1000

int counter = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void increment(void *p) {
    pthread_mutex_lock(&lock);
    counter++;
    pthread_mutex_unlock(&lock);
}

int main() {
    dispatch_queue_t *q = dispatch_queue_create(SERIAL);

    for (int i = 0; i < N; i++) {
        dispatch_sync(q, task_create(increment, NULL, "sync"));
    }

    printf("counter = %d\n", counter);

    dispatch_queue_destroy(q);

    return 0;
}