#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]){
    if(argc < 2){
        fprintf(2, "Usage: Findppid <num>\n");
        exit(1);
    }

    int n = atoi(argv[1]);

    for(int i = 0; i < n; i++){
        int pid = fork();

        if(pid < 0){
            fprintf(2, "fork failed\n");
            exit(1);
        }

        if (pid > 0){
            wait(0);
            printf("my ID is %d, my parent ID is %d\n", getpid(), getppid());
            exit(0);
        }
    }

    printf("my ID is %d, my parent ID is %d\n", getpid(), getppid());
    exit(0);
}