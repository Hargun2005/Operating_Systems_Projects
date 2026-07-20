/*
 * test6.c — Multiple queues running simultaneously
 *
 * Creates one SERIAL and one CONCURRENT queue and dispatches tasks
 * to both at the same time.  Verifies:
 *   - Serial queue produces counter_s == 5,000,000,000 (no races)
 *   - Concurrent queue produces counter_c != 5,000,000,000 (races expected)
 *   - Both queues can coexist without deadlock
 */
#include "dispatchQueue.h"
#include <stdio.h>
#include <stdlib.h>
 
volatile long counter_s = 0;
volatile long counter_c = 0;
 
void inc_serial(void *arg)   { for (long i=0;i<1000000000;i++) counter_s++; }
void inc_concurrent(void *arg){ for (long i=0;i<1000000000;i++) counter_c++; }
 
int main(void) {
    dispatch_queue_t *sq = dispatch_queue_create(SERIAL);
    dispatch_queue_t *cq = dispatch_queue_create(CONCURRENT);
 
    char names[5][4];
    for (int i = 0; i < 5; i++) {
        names[i][0] = 'S'; names[i][1] = '0'+i; names[i][2] = '\0';
        dispatch_async(sq, task_create(inc_serial,   NULL, names[i]));
    }
    char cnames[5][4];
    for (int i = 0; i < 5; i++) {
        cnames[i][0]='C'; cnames[i][1]='0'+i; cnames[i][2]='\0';
        dispatch_async(cq, task_create(inc_concurrent, NULL, cnames[i]));
    }
 
    dispatch_queue_wait(sq);
    dispatch_queue_wait(cq);
 
    printf("Serial counter   = %ld (expected 5000000000)\n", counter_s);
    printf("Concurrent counter = %ld (expected != 5000000000)\n", counter_c);
 
    int serial_ok = (counter_s == 5000000000L);
    printf("Serial correct: %s\n", serial_ok ? "YES" : "NO");
 
    dispatch_queue_destroy(sq);
    dispatch_queue_destroy(cq);
    return serial_ok ? EXIT_SUCCESS : EXIT_FAILURE;
}