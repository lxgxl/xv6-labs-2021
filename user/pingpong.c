#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
    int p[2];
    char buf[2] = {0};
    int child_pid = 0;
    int status = 0;

    if (argc != 1) {
        fprintf(2, "Usage: pingpong\n");
        exit(1);
    }

    // create a pipe. p[0] is used to read, p[1] is used to write
    pipe(p);

    // fork a child process. for child it will return 0; for parent it will return child pid(>0)
    child_pid = fork();

    if (child_pid > 0) {
        // parent
        write(p[1], "P", 1);
        wait(&status);  // wait child exit
        read(p[0], buf, 1);
        printf("%d: received pong\n", getpid());
    } else if (child_pid == 0) {
        // child
        read(p[0], buf, 1);
        printf("%d: received ping\n", getpid());
        write(p[1], "P", 1);
    } else {
        fprintf(2, "fork error\n");
        exit(-1);
    }

    close(p[0]);
    close(p[1]);
    exit(0);
}
