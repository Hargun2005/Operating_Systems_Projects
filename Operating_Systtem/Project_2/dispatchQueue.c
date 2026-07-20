#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include "dispatchQueue.h"

static __thread dispatch_queue_t *current_queue = NULL;



static int get_physical_cores() {
    long cores = sysconf(_SC_NPROCESSORS_ONLN);

    if (cores < 1){
        return 1;
    }

    return (int)cores;
}


task_t *task_create(void (*work)(void *), void *param, char *name){
    task_t *task = malloc(sizeof(task_t));
    if(!task) error_exit("malloc");
    task->work = work;
    task->params = param;
    if(name) {
        strncpy(task->name, name, sizeof(task->name)-1);
        task->name[sizeof(task->name)-1] = '\0';
    } else {
        task->name[0] = '\0';
    }
    task->type = ASYNC;
    task->sync_inited = 0;
    task->next = NULL;
    return task;
}

void task_destroy(task_t *task){
    free(task);
}


static int enqueue_task(dispatch_queue_t *queue, task_t *task) {
    int accepted = 0;

    pthread_mutex_lock(&queue->lock);
    if (queue->stopping || queue->ignore_after_wait) {
        pthread_mutex_unlock(&queue->lock);
        return 0;
    }

    task->next = NULL;
    if (queue->tail) {
        queue->tail->next = task;
        queue->tail = task;
    } else {
        queue->head = queue->tail = task;
    }

    pthread_mutex_unlock(&queue->lock);

    sem_post(&queue->task_count);
    accepted = 1;
    return accepted;
}


static void *worker_start(void *arg){
    dispatch_queue_thread_t *wt = (dispatch_queue_thread_t *)arg;
    dispatch_queue_t *q = wt->queue;
    while (1) {
        sem_wait(&q->task_count);
        pthread_mutex_lock(&q->lock);

        if (q->stopping && q->head == NULL) {
            pthread_mutex_unlock(&q->lock);
            break;
        }
        // dequeue head (FIFO)
        task_t *t = q->head;
        if (t) {
            q->head = t->next;
            if (q->head == NULL) q->tail = NULL;
            q->running++;
        }
        wt->task =t;
        pthread_mutex_unlock(&q->lock);

        if (!t) continue;
        current_queue = q;
        t->work(t->params);
        current_queue = NULL;

        pthread_mutex_lock(&q->lock);
        q->running--;
        if (q->head == NULL && q->running == 0) {
            pthread_cond_broadcast(&q->cond);
        }
        pthread_mutex_unlock(&q->lock);

        // signal sync caller or destroy task for async
        if (t->sync_inited) {
            sem_post(&t->done);
        } else {
            task_destroy(t);
        }
        wt->task=NULL;
    }
    return NULL;
}


dispatch_queue_t *dispatch_queue_create(queue_type_t queueType) {
    dispatch_queue_t *q = malloc(sizeof(dispatch_queue_t));
    if(!q) error_exit("malloc");
    q->queue_type = queueType;
    pthread_mutex_init(&q->lock, NULL);
    pthread_cond_init(&q->cond, NULL);
    sem_init(&q->task_count,0,0);
    q->head = q->tail = NULL;
    q->stopping = 0;
    q->running = 0;
    q->ignore_after_wait = 0;

    q->thread_count = (queueType == SERIAL) ? 1 : get_physical_cores();
    q->workers = calloc(q->thread_count, sizeof(dispatch_queue_thread_t));
    if(!q->workers) error_exit("calloc");

    for (int i = 0; i < q->thread_count; i++){
        q->workers[i].queue = q;
        q->workers[i].task = NULL;
        sem_init(&q->workers[i].thread_semaphore, 0, 0);
        if(pthread_create(&q->workers[i].thread, NULL, worker_start, &q->workers[i]) != 0){
            error_exit("pthread_create");
        }
    }

    return q;
}


void dispatch_queue_destroy(dispatch_queue_t *queue) {
    if(!queue) return;
    pthread_mutex_lock(&queue->lock);
    queue->stopping = 1;
    queue->ignore_after_wait = 1;
    task_t *pending = queue->head;
    queue->head = NULL;
    queue->tail = NULL;
    pthread_mutex_unlock(&queue->lock);

    while(pending){
        task_t *next = pending->next;
        task_destroy(pending);
        pending = next;
    }

    for (int i = 0; i < queue->thread_count; i++){
        pthread_cancel(queue->workers[i].thread);
    }

    for (int i = 0; i < queue->thread_count; i++){
        sem_post(&queue->task_count);
    }

    for (int i = 0; i < queue->thread_count; i++){
        pthread_join(queue->workers[i].thread, NULL);
        if(queue->workers[i].task != NULL){
            task_destroy(queue->workers[i].task);
            queue->workers[i].task =NULL;
        }
        sem_destroy(&queue->workers[i].thread_semaphore);
    }

    // // free remaining tasks
    // task_t *t = pending;
    // while (t) {
    //     task_t *next = t->next;
    //     task_destroy(t);
    //     t = next;
    // }

    sem_destroy(&queue->task_count);

    free(queue->workers);
    pthread_mutex_destroy(&queue->lock);
    pthread_cond_destroy(&queue->cond);
    free(queue);
}


void dispatch_async(dispatch_queue_t *queue, task_t *task) {
    if (!queue || !task) return;

    if (!enqueue_task(queue, task)) {
        task_destroy(task);
        return;
    }
}


void dispatch_sync(dispatch_queue_t *queue, task_t *task) {
    if (!queue || !task) return;
    if (current_queue == queue && queue->queue_type == SERIAL) {
        task->work(task->params);
        task_destroy(task);
        return;
    }
    pthread_mutex_lock(&queue->lock);
    if (queue->stopping || queue->ignore_after_wait) {
        pthread_mutex_unlock(&queue->lock);
        task_destroy(task);
        return;
    }
    pthread_mutex_unlock(&queue->lock);
    // prepare sync semaphore inside task
    sem_init(&task->done, 0, 0);
    task->sync_inited = 1;
    task->type = SYNC;
    if (!enqueue_task(queue, task)) {
        sem_destroy(&task->done);
        task_destroy(task);
        return;
    }
    sem_wait(&task->done);
    sem_destroy(&task->done);
    task_destroy(task);
}


void dispatch_queue_wait(dispatch_queue_t *queue) {
    if(!queue) return;
    pthread_mutex_lock(&queue->lock);
    /* Mark that tasks added after this call should be ignored. */
    queue->ignore_after_wait = 1;
    while (queue->head != NULL || queue->running > 0) {
        pthread_cond_wait(&queue->cond, &queue->lock);
    }
    pthread_mutex_unlock(&queue->lock);
}