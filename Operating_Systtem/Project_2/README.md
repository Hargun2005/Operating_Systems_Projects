# Thread Pools and Dispatch Queues

This project implements a lightweight **dispatch queue and thread pool library in C** as part of SOFTENG 370 — Operating Systems.

The code focuses on creating reusable worker threads, storing submitted tasks in a FIFO queue, supporting both serial and concurrent execution, and providing synchronous and asynchronous dispatch operations.

---

## Project Files

```text
Assignment-2/
├── num_cores.c
├── dispatchQueue.c
├── dispatchQueue.h
└── README.md
```

### `num_cores.c`

A standalone C program that detects and prints the number of logical CPU cores available on the machine.

The number of available cores is also used when creating a concurrent dispatch queue so that the queue can create an appropriate number of worker threads.

---

### `dispatchQueue.h`

Contains the public types and function declarations used by the dispatch queue implementation.

The implementation remains compatible with the provided interface while using additional internal data where required.

---

### `dispatchQueue.c`

Contains the main implementation of the dispatch queue and thread pool.

The code implements:

- task creation;
- task destruction;
- serial dispatch queues;
- concurrent dispatch queues;
- synchronous task submission;
- asynchronous task submission;
- waiting for queued work to complete;
- dispatch queue destruction and resource cleanup.

---

# Dispatch Queue Design

A dispatch queue combines:

```text
Submitted Tasks
      |
      v
+----------------+
|   FIFO Queue   |
+----------------+
      |
      v
 Worker Thread(s)
```

Tasks are added to the queue in the order they are submitted.

Worker threads retrieve tasks from the front of the queue and execute the task's stored work function.

The number of worker threads depends on the queue type.

---

# Queue Types

## SERIAL Queue

A serial queue uses a single worker thread.

```text
Task A
  |
  v
Task B
  |
  v
Task C
  |
  v
Task D
```

Because only one worker executes tasks, one task must finish before the next task starts.

This preserves task execution order.

Example:

```c
dispatch_queue_t *queue = dispatch_queue_create(SERIAL);
```

Tasks submitted in the order:

```text
A -> B -> C -> D
```

are executed one at a time in the same order.

---

## CONCURRENT Queue

A concurrent queue creates multiple worker threads.

```text
              +--> Worker 1
Task Queue ---+--> Worker 2
              +--> Worker 3
              +--> ...
```

Tasks are removed from the queue in FIFO order, but multiple tasks can execute at the same time.

The implementation uses the number of logical CPU cores to determine the worker pool size.

Example:

```c
dispatch_queue_t *queue = dispatch_queue_create(CONCURRENT);
```

Because several workers may run simultaneously, task completion order is not guaranteed.

---

# Implemented API

## `dispatch_queue_create()`

```c
dispatch_queue_t *dispatch_queue_create(queue_type_t type);
```

Creates a new dispatch queue.

The implementation:

- creates the queue structure;
- initializes the task queue;
- initializes the synchronization resources used by the queue;
- creates the worker thread or worker thread pool;
- configures the queue as either `SERIAL` or `CONCURRENT`.

A serial queue creates one worker thread.

A concurrent queue creates a worker pool based on the number of available logical CPU cores.

---

## `dispatch_queue_destroy()`

```c
void dispatch_queue_destroy(dispatch_queue_t *queue);
```

Destroys a dispatch queue and releases the resources created for it.

The implementation handles cleanup of resources associated with:

- worker threads;
- queued task structures;
- synchronization objects;
- queue memory.

---

## `task_create()`

```c
task_t *task_create(...);
```

Creates a task that can be submitted to a dispatch queue.

Each task stores:

- the function that should be executed;
- the parameter passed to the function;
- the task name.

Conceptually:

```text
Task
├── Work Function
├── Parameter
└── Name
```

The returned task can then be submitted using either `dispatch_sync()` or `dispatch_async()`.

---

## `task_destroy()`

```c
void task_destroy(task_t *task);
```

Releases the memory allocated for a task after that task has finished executing.

Task cleanup is handled by the dispatch queue implementation after execution completes.

---

# Synchronous Dispatch

## `dispatch_sync()`

```c
void dispatch_sync(dispatch_queue_t *queue, task_t *task);
```

Submits a task to the queue and blocks the calling thread until that specific task has completed.

Example:

```c
task_t *task = task_create(work, NULL, "example");

dispatch_sync(queue, task);

printf("Task completed\n");
```

Execution behaves like:

```text
Caller submits task
        |
        v
Caller waits
        |
        v
Worker executes task
        |
        v
Task finishes
        |
        v
Caller continues
```

This guarantees that code after `dispatch_sync()` does not run until the submitted task has finished.

---

# Asynchronous Dispatch

## `dispatch_async()`

```c
void dispatch_async(dispatch_queue_t *queue, task_t *task);
```

Submits a task to the queue and returns immediately.

Example:

```c
task_t *task = task_create(work, NULL, "example");

dispatch_async(queue, task);

printf("Task submitted\n");
```

Execution behaves like:

```text
Caller submits task
        |
        +--------------------+
        |                    |
        v                    v
Caller continues       Worker executes task
```

The caller does not wait for the submitted task to finish.

---

# Waiting for Queued Tasks

## `dispatch_queue_wait()`

```c
void dispatch_queue_wait(dispatch_queue_t *queue);
```

Blocks the calling thread until the tasks that were already submitted to the queue have completed.

Example:

```c
dispatch_async(queue, task1);
dispatch_async(queue, task2);
dispatch_async(queue, task3);

dispatch_queue_wait(queue);

printf("Submitted tasks completed\n");
```

This makes it possible to submit several tasks asynchronously and then wait for their completion before continuing.

---

# Worker Thread Behaviour

Worker threads repeatedly wait for tasks and execute them when work becomes available.

The worker flow can be represented as:

```text
Worker Starts
     |
     v
Wait for Task
     |
     v
Retrieve Next Task
     |
     v
Execute Work Function
     |
     v
Destroy Completed Task
     |
     v
Wait for Next Task
```

This allows worker threads to be reused rather than creating a new thread for every submitted task.

---

# FIFO Task Queue

Submitted tasks are stored in a linked-list-based queue.

The queue behaves as FIFO:

```text
Front                           Rear
  |                               |
  v                               v
Task A -> Task B -> Task C -> Task D
```

Tasks are added at the rear of the queue and removed from the front.

This preserves dispatch order.

For a `SERIAL` queue, execution also remains strictly ordered because only one worker thread is available.

For a `CONCURRENT` queue, tasks are still taken from the queue in order, but several workers may execute different tasks at the same time.

---

# Synchronisation

Because worker threads and the calling thread may access the task queue at the same time, the implementation protects shared queue state using synchronization primitives.

The synchronization logic is used to coordinate:

- access to the task list;
- workers waiting for new tasks;
- synchronous callers waiting for a task to finish;
- callers waiting for submitted tasks to complete;
- worker shutdown.

This prevents simultaneous queue operations from corrupting the shared task list.

---

# CPU Core Detection

`num_cores.c` reports the number of logical CPU cores available on the machine.

Example output:

```text
This machine has 8 cores.
```

The dispatch queue implementation uses this information when creating a `CONCURRENT` queue.

Conceptually:

```text
N logical CPU cores
        |
        v
N worker threads
```

A `SERIAL` queue always uses one worker thread.

---

# Example Usage

## Synchronous Task

```c
dispatch_queue_t *queue =
    dispatch_queue_create(CONCURRENT);

task_t *task =
    task_create(work, NULL, "work");

dispatch_sync(queue, task);

dispatch_queue_destroy(queue);
```

The caller waits until `work` has completed.

---

## Asynchronous Tasks

```c
dispatch_queue_t *queue =
    dispatch_queue_create(CONCURRENT);

dispatch_async(
    queue,
    task_create(work1, NULL, "work1")
);

dispatch_async(
    queue,
    task_create(work2, NULL, "work2")
);

dispatch_queue_wait(queue);

dispatch_queue_destroy(queue);
```

Both tasks can be executed by the worker pool before the queue is destroyed.

---

## Serial Execution

```c
dispatch_queue_t *queue =
    dispatch_queue_create(SERIAL);

dispatch_async(
    queue,
    task_create(task_a, NULL, "A")
);

dispatch_async(
    queue,
    task_create(task_b, NULL, "B")
);

dispatch_queue_wait(queue);

dispatch_queue_destroy(queue);
```

Because the queue is serial, `task_a` completes before `task_b` begins.

---

# Building

Compile `num_cores.c`:

```bash
gcc num_cores.c -o num_cores
```

Run it:

```bash
./num_cores
```

Compile a program that uses the dispatch queue implementation:

```bash
gcc main.c dispatchQueue.c -o program -pthread
```

The `-pthread` option is required because the implementation uses POSIX threads.

---

# Key Features Implemented

- Reusable worker threads
- FIFO task queue
- Serial dispatch queues
- Concurrent dispatch queues
- Synchronous dispatch
- Asynchronous dispatch
- Waiting for submitted tasks
- Automatic task cleanup after execution
- Queue destruction and resource cleanup
- Logical CPU core detection
- Thread-safe access to shared queue state

---

# Skills Demonstrated

This project gave me practical experience with:

- POSIX threads in C;
- creating and managing worker threads;
- implementing a thread pool;
- designing a FIFO dispatch queue;
- coordinating shared state between threads;
- synchronous and asynchronous execution;
- serial and concurrent task scheduling;
- dynamic memory management;
- linked-list-based queues;
- cleanup of concurrent resources.

---

# What I Learned

This assignment helped me understand how a thread pool can reuse a fixed set of worker threads to execute many tasks.

The main implementation challenge was coordinating multiple threads around a shared queue while maintaining the required behaviour for both serial and concurrent queues.

The project also demonstrated the difference between task submission and task completion.

`dispatch_async()` allows the caller to continue immediately, while `dispatch_sync()` waits for a particular task to complete. `dispatch_queue_wait()` provides a separate mechanism for waiting until previously submitted work has finished.

Implementing both queue types also showed how the same FIFO task structure can support different execution behaviour simply by changing the number of available worker threads.

---

# Academic Notice

This repository contains work completed for **SOFTENG 370 — Operating Systems** at the University of Auckland.

It is shared for portfolio and educational purposes and should not be used to copy solutions for current or future coursework.

---

# Author

**Hargun Singh**
