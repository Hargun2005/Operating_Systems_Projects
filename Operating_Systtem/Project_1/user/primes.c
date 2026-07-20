#include "kernel/types.h"
#include "user/user.h"

void
run_stage(int in_fd)
{
    int prime;
    int num;

    // No number left -> stop
    if (read(in_fd, &prime, sizeof(int)) == 0) {
        close(in_fd);
        exit(0);
    }

    printf("%d\n", prime);

    int p[2];
    pipe(p);

    int pid = fork();
    if (pid < 0) {
        fprintf(2, "fork failed\n");
        close(in_fd);
        close(p[0]);
        close(p[1]);
        exit(1);
    }

    if (pid == 0) {
        // Child becomes the next filter stage
        close(p[1]);
        close(in_fd);
        in_fd = p[0];

        // Loop instead of recursion
        while (1) {
            if (read(in_fd, &prime, sizeof(int)) == 0) {
                close(in_fd);
                exit(0);
            }

            printf("%d\n", prime);

            int nextp[2];
            pipe(nextp);

            int nextpid = fork();
            if (nextpid < 0) {
                fprintf(2, "fork failed\n");
                close(in_fd);
                close(nextp[0]);
                close(nextp[1]);
                exit(1);
            }

            if (nextpid == 0) {
                close(nextp[1]);
                close(in_fd);
                in_fd = nextp[0];
                continue;
            } else {
                close(nextp[0]);
                while (read(in_fd, &num, sizeof(int)) > 0) {
                    if (num % prime != 0) {
                        write(nextp[1], &num, sizeof(int));
                    }
                }
                close(in_fd);
                close(nextp[1]);
                wait(0);
                exit(0);
            }
        }
    } else {
        // Parent filters using the first prime
        close(p[0]);

        while (read(in_fd, &num, sizeof(int)) > 0) {
            if (num % prime != 0) {
                write(p[1], &num, sizeof(int));
            }
        }

        close(in_fd);
        close(p[1]);
        wait(0);
        exit(0);
    }
}

int
main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(2, "Usage: primes <num>\n");
        exit(1);
    }

    int n = atoi(argv[1]);
    if (n < 2) {
        exit(0);
    }

    int p[2];
    pipe(p);

    int pid = fork();
    if (pid < 0) {
        fprintf(2, "fork failed\n");
        close(p[0]);
        close(p[1]);
        exit(1);
    }

    if (pid == 0) {
        close(p[1]);
        run_stage(p[0]);
    } else {
        close(p[0]);
        for (int i = 2; i <= n; i++) {
            write(p[1], &i, sizeof(int));
        }
        close(p[1]);
        wait(0);
        exit(0);
    }

    exit(0);
}