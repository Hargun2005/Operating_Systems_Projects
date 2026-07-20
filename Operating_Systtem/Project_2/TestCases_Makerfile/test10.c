// Many tiny tasks stress test

#include "dispatchQueue.h"
#include <stdio.h>
#include <pthread.h>

#define N 1000

int counter = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void inc(void *p) {
    pthread_mutex_lock(&lock);
    counter++;
    pthread_mutex_unlock(&lock);
}

int main() {
    dispatch_queue_t *q = dispatch_queue_create(CONCURRENT);

    for (int i = 0; i < N; i++) {
        dispatch_async(q, task_create(inc, NULL, "inc"));
    }

    dispatch_queue_wait(q);
    dispatch_queue_destroy(q);

    printf("counter = %d\n", counter);
}