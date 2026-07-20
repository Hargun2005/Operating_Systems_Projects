// Same serial queue + nested async

// #include "dispatchQueue.h"
// #include <stdio.h>
//  dispatch_queue_t *q;


// void inner(void *p) {
//     printf("inner async\n");
// }

// void outer(void *p) {
//     printf("outer start\n");
//     dispatch_sync(q, task_create(inner, NULL, "inner"));
//     printf("outer end\n");
// }

// int main() {
//     dispatch_queue_t *q1 = dispatch_queue_create(CONCURRENT);
//     q = dispatch_queue_create(CONCURRENT);

//     dispatch_async(q1, task_create(outer, NULL, "outer"));

//     dispatch_queue_wait(q1);
//     dispatch_queue_wait(q);
//     dispatch_queue_destroy(q1);
//     dispatch_queue_destroy(q);

//     printf("done\n");
//     return 0;
// }


// //Same CONCURRENT queue + nested async

// #include "dispatchQueue.h"
// #include <stdio.h>

// dispatch_queue_t *q;

// void inner(void *p) {
//     printf("inner async\n");
// }

// void outer(void *p) {
//     printf("outer start\n");
//     dispatch_async(q, task_create(inner, NULL, "inner"));
//     printf("outer end\n");
// }

// int main() {
//     q = dispatch_queue_create(CONCURRENT);

//     dispatch_async(q, task_create(outer, NULL, "outer"));

//     dispatch_queue_wait(q);
//     dispatch_queue_destroy(q);

//     printf("done\n");
//     return 0;
// }

//////////////////////////////////////////
//3. Same CONCURRENT queue + nested sync

// #include "dispatchQueue.h"
// #include <stdio.h>

// dispatch_queue_t *q;

// void inner(void *p) {
//     printf("inner sync\n");
// }

// void outer(void *p) {
//     printf("outer start\n");
//     dispatch_sync(q, task_create(inner, NULL, "inner"));
//     printf("outer end\n");
// }

// int main() {
//     q = dispatch_queue_create(CONCURRENT);

//     dispatch_async(q, task_create(outer, NULL, "outer"));

//     dispatch_queue_wait(q);
//     dispatch_queue_destroy(q);

//     printf("done\n");
//     return 0;
// }

//////////////////////////////

//4. Different queues + nested async only

// #include "dispatchQueue.h"
// #include <stdio.h>

// dispatch_queue_t *q2;

// void inner(void *p) {
//     printf("inner async on q2\n");
// }

// void outer(void *p) {
//     printf("outer start\n");
//     dispatch_async(q2, task_create(inner, NULL, "inner"));
//     printf("outer end\n");
// }

// int main() {
//     dispatch_queue_t *q1 = dispatch_queue_create(CONCURRENT);
//     q2 = dispatch_queue_create(CONCURRENT);

//     dispatch_async(q1, task_create(outer, NULL, "outer"));

//     dispatch_queue_wait(q1);
//     dispatch_queue_wait(q2);

//     dispatch_queue_destroy(q1);
//     dispatch_queue_destroy(q2);

//     printf("done\n");
//     return 0;
// }


// ////////////////////////////////////

#include "dispatchQueue.h"
#include <stdio.h>
#include <unistd.h>

#define N 20

dispatch_queue_t *q;

void inner(void *p) {
    int id = *(int *)p;
    printf("inner %d\n", id);
}

void outer(void *p) {
    int id = *(int *)p;

    printf("outer %d start\n", id);

    dispatch_sync(q, task_create(inner, p, "inner"));

    printf("outer %d end\n", id);
}

int main() {
    q = dispatch_queue_create(CONCURRENT);

    int ids[N];

    for (int i = 0; i < N; i++) {
        ids[i] = i;
        dispatch_async(q, task_create(outer, &ids[i], "outer"));
    }

    dispatch_queue_wait(q);
    dispatch_queue_destroy(q);

    printf("done\n");
    return 0;
}