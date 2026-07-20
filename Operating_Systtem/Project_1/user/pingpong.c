#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    int p1[2], p2[2], p3[2], p4[2];
    char buf[5];

    pipe(p1);
    pipe(p2);
    pipe(p3);
    pipe(p4);

    int pid1 = fork();
    if (pid1 == 0){

        //child 1
        close(p1[1]);
        close(p2[0]);

        close(p3[0]);
        close(p3[1]);
        close(p4[0]);
        close(p4[1]);

        read(p1[0], buf, 4);
        printf("%d: pong\n", getpid());
        write(p2[1], "ACK", 3);

        close(p1[0]);
        close(p2[1]);
        exit(0);
    }

    int pid2 = fork();
    if (pid2 == 0){
        close(p3[1]);
        close(p4[0]);

        close(p1[0]);
        close(p1[1]);
        close(p2[0]);
        close(p2[1]);

        read(p3[0], buf, 4);
        printf("%d: pong\n", getpid());
        write(p4[1], "ACK", 3);

        close(p3[0]);
        close(p4[1]);
        exit(0);
    }

    close(p1[0]);
    close(p2[1]);
    close(p3[0]);
    close(p4[1]);

    write(p1[1], "ping", 4);
    write(p3[1], "ping", 4);

    read(p2[0], buf, 3);
    read(p4[0], buf, 3);

    close(p1[1]);
    close(p2[0]);
    close(p3[1]);
    close(p4[0]);

    wait(0);
    wait(0);

    exit(0);
}