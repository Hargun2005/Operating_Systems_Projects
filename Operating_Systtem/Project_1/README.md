# xv6 Basics and Priority Scheduler

A collection of operating-systems exercises completed using **xv6**, a small Unix-like teaching operating system for the RISC-V architecture.

This assignment focused on two areas:

1. **xv6 basics** — processes, system calls, pipes, inter-process communication, and process chains.
2. **Priority scheduling** — extending the xv6 kernel with a two-level priority scheduler and process statistics.

---

## Overview

The assignment develops practical experience with low-level operating-system concepts by modifying and extending xv6.

The main tasks include:

- implementing a user-level `sleep` program;
- building a multi-process `pingpong` program with pipes;
- adding a custom `getppid()` system call;
- creating a parent-child process chain;
- implementing a concurrent prime sieve using recursive processes and pipes;
- computing sums of consecutive prime numbers;
- extending xv6 with a strict two-level priority scheduler;
- adding `setpri()` and `getpinfo()` system calls;
- tracking per-process CPU ticks at each priority level.

---

## Technologies and Concepts

- C
- xv6
- RISC-V
- QEMU
- Linux
- Processes
- System calls
- Inter-process communication
- Pipes
- `fork()`
- `wait()`
- Process scheduling
- Round-robin scheduling
- Priority scheduling
- Kernel modification

---

## Part 1 — xv6 Basics

### Task 1 — `sleep`

The first task implements a user-level `sleep` command.

The program:

- accepts a number of clock ticks as a command-line argument;
- converts the argument using `atoi()`;
- calls the xv6 `sleep()` system call;
- handles missing arguments;
- exits cleanly when finished.

Example:

```bash
$ sleep 10
$
```

This task introduces the structure of xv6 user programs and demonstrates how a user-space program invokes an existing kernel system call.

---

### Task 2 — `pingpong`

The `pingpong` program demonstrates inter-process communication using pipes.

The design contains:

- one parent process;
- two child processes;
- two parent-to-child pipes;
- two child-to-parent pipes.

The parent sends a `"ping"` message to each child. Each child responds with an acknowledgement and prints its process ID followed by `pong`.

Example:

```text
$ pingpong
5: pong
6: pong
```

A key part of the implementation is correctly closing unused pipe ends. Leaving unnecessary write descriptors open can prevent readers from detecting end-of-file and may cause processes to block indefinitely.

The parent also waits for both child processes to terminate.

---

### Task 3 — `getppid()` System Call

This task extends the xv6 kernel by adding a new system call:

```c
int getppid(void);
```

The system call returns the process ID of the calling process's parent.

Adding the system call requires changes across the system-call interface, including:

```text
kernel/syscall.h
kernel/syscall.c
kernel/sysproc.c
user/user.h
user/usys.pl
```

The implementation demonstrates how a system call moves through multiple layers:

```text
User Program
    |
    v
User-Space System Call Stub
    |
    v
System Call Number
    |
    v
Kernel Dispatch Table
    |
    v
Kernel Implementation
```

#### `findppid`

A `findppid` user program uses the new system call to construct a linear process chain.

Each process creates one child and waits for it. Because the deepest child prints first, the process chain is displayed while the recursive structure unwinds.

Example:

```text
$ findppid 3
my ID is 13, my parent ID is 12
my ID is 12, my parent ID is 11
my ID is 11, my parent ID is 10
my ID is 10, my parent ID is 2
```

This task provides practical experience with:

- kernel extensions;
- system-call registration;
- process relationships;
- `fork()`;
- `wait()`;
- parent process information.

---

### Task 4 — Concurrent Prime Sieve

This task implements a concurrent version of the Sieve of Eratosthenes using a chain of xv6 processes connected by pipes.

The general structure is:

```text
Generator
   |
   v
Filter for 2
   |
   v
Filter for 3
   |
   v
Filter for 5
   |
   v
...
```

Each filter process:

1. reads the first available number from its input pipe;
2. treats that number as the next prime;
3. prints the prime;
4. creates a new pipe;
5. forks a child process for the next filter stage;
6. forwards only numbers that are not divisible by the current prime;
7. closes the output pipe so the child can detect EOF;
8. waits for the child before exiting.

Example:

```text
$ primes 20
2
3
5
7
11
13
17
19
```

This task combines several operating-system concepts:

- recursive process creation;
- process pipelines;
- pipe-based communication;
- EOF handling;
- file descriptor management;
- process synchronisation.

---

### Task 5 — `primes_sum`

The `primes_sum` program extends the prime-number logic by printing the sum of every pair of consecutive primes.

For example:

```text
2 + 3  = 5
3 + 5  = 8
5 + 7  = 12
7 + 11 = 18
```

Example output:

```text
$ primes_sum 20
5
8
12
18
24
30
36
```

The implementation can reuse the prime-sieve logic while tracking the previously discovered prime and combining it with the current prime.

This task demonstrates code reuse and state tracking across a stream of generated values.

---

## Part 2 — Priority-Based Scheduler

The second part of the assignment modifies the xv6 scheduler.

The scheduler supports two priority levels:

```text
Priority 1 = Low
Priority 2 = High
```

All processes begin at priority level 1.

---

### Scheduling Rules

#### Rule 1 — Two Priority Levels

Every process has a current priority of either:

```text
1 — low priority
2 — high priority
```

New processes begin at priority level 1.

---

#### Rule 2 — Strict Priority

A runnable priority-1 process must not execute while any runnable priority-2 process exists.

Conceptually:

```text
Search for RUNNABLE priority-2 process
            |
            v
        Found one?
         /     \
       Yes      No
       |         |
       v         v
Run priority-2  Search priority-1
process         processes
```

This gives high-priority processes strict precedence over low-priority processes.

---

#### Rule 3 — Round-Robin Within a Priority

Processes with the same priority share CPU time using round-robin scheduling.

Therefore, the scheduler combines:

- strict priority between different levels;
- round-robin scheduling among processes at the same level.

---

## `setpri()` System Call

The scheduler extension introduces:

```c
int setpri(int num);
```

This system call allows the calling process to change its priority.

Valid priorities are:

```text
1
2
```

The function returns:

```text
0  — success
-1 — invalid priority or error
```

---

## `getpinfo()` System Call

The assignment also introduces:

```c
int getpinfo(struct pstat *);
```

This system call exposes process scheduling information to user space.

The process statistics structure contains information such as:

```c
struct pstat {
    int inuse[NPROC];
    int pid[NPROC];
    int priority[NPROC];
    int ticks[NPROC][3];
};
```

The fields track:

- whether a process-table entry is currently in use;
- the process ID;
- the process's current priority;
- CPU ticks accumulated at each priority level.

Index `0` of the `ticks` array is unused, while indices `1` and `2` represent the two priority levels.

---

## Scheduler Design

The scheduler performs two priority-aware passes.

```text
1. Scan for RUNNABLE priority-2 processes
2. Run a priority-2 process when one is available
3. Otherwise scan for RUNNABLE priority-1 processes
4. Run a priority-1 process
5. Repeat
```

Processes at the same priority continue to receive CPU time in round-robin order.

For deterministic scheduler testing, the xv6 configuration is run with a single CPU.

---

## Key System Calls Used

### `fork()`

Creates a new child process.

```c
int pid = fork();

if (pid == 0) {
    // Child
} else {
    // Parent
}
```

The child receives `0`, while the parent receives the child's process ID.

---

### `pipe()`

Creates a unidirectional communication channel.

```c
int p[2];
pipe(p);
```

```text
p[0] = read end
p[1] = write end
```

For two-way communication, two separate pipes are required.

---

### `read()` and `write()`

Used to transfer bytes through pipes.

```c
read(fd, buffer, size);
write(fd, buffer, size);
```

Pipes behave as byte streams rather than message-based channels.

---

### `wait()`

Allows a parent process to wait until one of its children exits.

```c
wait(0);
```

This is used throughout the assignment to synchronise parent and child processes and prevent orphaned execution flows.

---

## Running xv6

Clone the repository:

```bash
git clone paste the link
```

Enter the project directory:

```bash
cd xv6-labs
```

Build and start xv6:

```bash
make qemu
```

To exit QEMU:

```text
Ctrl-a
x
```

To inspect running processes from xv6:

```text
Ctrl-p
```

The assignment was designed to run in an Ubuntu 24.04-based environment with the required xv6 toolchain installed.

---

## Example Commands

```bash
sleep 10
```

```bash
pingpong
```

```bash
findppid 3
```

```bash
primes 20
```

```bash
primes_sum 20
```

---

## Skills Demonstrated

This assignment strengthened my practical understanding of:

- process creation and lifecycle management;
- parent-child process relationships;
- inter-process communication;
- Unix pipes;
- file descriptor management;
- blocking and EOF behaviour;
- recursive process pipelines;
- system-call implementation;
- the user-space/kernel-space boundary;
- kernel-level process scheduling;
- strict priority scheduling;
- round-robin scheduling;
- per-process CPU accounting;
- debugging low-level concurrent programs.

---

## What I Learned

Working directly with xv6 made operating-system concepts much more concrete.

The first part of the assignment showed how processes cooperate through pipes and how small mistakes in file-descriptor management can cause blocking behaviour or prevent EOF from being detected.

Adding `getppid()` demonstrated that even a small system call requires changes across several layers of the operating system.

The concurrent prime sieve showed how an algorithm can be expressed as a pipeline of processes, with each stage performing one part of the computation.

The scheduler extension provided experience modifying the behaviour of the kernel itself. It demonstrated how scheduling policy affects process execution and how strict priority can be combined with round-robin scheduling.

---

## Repository Structure

The exact file layout depends on the final xv6 implementation, but the main assignment components are organised around:

```text
xv6-labs/
├── kernel/
│   ├── proc.c
│   ├── proc.h
│   ├── syscall.c
│   ├── syscall.h
│   └── sysproc.c
│
├── user/
│   ├── sleep.c
│   ├── pingpong.c
│   ├── findppid.c
│   ├── primes.c
│   ├── primes_sum.c
│   ├── user.h
│   └── usys.pl
│
├── Makefile
└── README.md
```

---

## Academic Notice

This repository documents my work and learning from **SOFTENG 370 — Operating Systems** at the University of Auckland.

It is intended for educational and portfolio purposes. The code and explanations should not be used to copy solutions for current or future coursework.

---

## Author

**Hargun Singh**
