/* 
 * File:   dispatchQueue.h
 * 
 *
 * 
 */

#ifndef DISPATCHQUEUE_H
#define	DISPATCHQUEUE_H

#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define error_exit(MESSAGE)     perror(MESSAGE), exit(EXIT_FAILURE)

    typedef enum { // whether dispatching a task synchronously or asynchronously
        ASYNC, SYNC
    } task_dispatch_type_t;
    
    typedef enum { // The type of dispatch queue.
        CONCURRENT, SERIAL
    } queue_type_t;

    typedef struct task {
        char name[64];              // to identify it when debugging
        void (*work)(void *);       // the function to perform
        void *params;               // parameters to pass to the function
        task_dispatch_type_t type;  // asynchronous or synchronous
        sem_t done;                 // semaphore used for sync tasks
        int sync_inited;            // whether `done` was initialized
        struct task *next;         // linked-list pointer for the queue
    } task_t;
    
    typedef struct dispatch_queue_t dispatch_queue_t; // the dispatch queue type
    typedef struct dispatch_queue_thread_t dispatch_queue_thread_t; // the dispatch queue thread type

    struct dispatch_queue_thread_t {
        dispatch_queue_t *queue; // the queue this thread is associated with
        pthread_t thread;        // the thread which runs the task
        sem_t thread_semaphore;  // 
        task_t *task;            // the current task for this thread
    };

    struct dispatch_queue_t {
        queue_type_t queue_type;            // the type of queue - serial or concurrent
        pthread_mutex_t lock;               // protects the queue
        pthread_cond_t cond;                // signalled when new tasks arrive or stopping
        sem_t task_count;
        task_t *head;                       // head of the task queue
        task_t *tail;                       // tail of the task queue
        dispatch_queue_thread_t *workers;   // worker thread wrappers
        int thread_count;                   // number of worker threads
        int stopping;                       // flag to indicate shutdown
        int running;                        // number of tasks currently running
        int ignore_after_wait;
    };
    
    task_t *task_create(void (*)(void *), void *, char*);
    
    void task_destroy(task_t *);

    dispatch_queue_t *dispatch_queue_create(queue_type_t);
    
    void dispatch_queue_destroy(dispatch_queue_t *);
    
    void dispatch_async(dispatch_queue_t *, task_t *);
    
    void dispatch_sync(dispatch_queue_t *, task_t *);
        
    void dispatch_queue_wait(dispatch_queue_t *);

#endif	/* DISPATCHQUEUE_H */