#include "kernel/types.h"
#include "user/user.h"

#define N 35

int main(int argc, char *argv[])
{
    int pprev[2];
    int pcur[2];
    int child_pid = 0;
    int status = 0;
    int i = 0;
    int first_num = 0;

    if (argc != 1) {
        fprintf(2, "Usage: pingpong\n");
        exit(1);
    }

    pipe(pcur);

    child_pid = fork();
    if (child_pid > 0) {
        printf("prime %d\n", 2);
        for (i = 3; i <= N; ++i) {
            if (i % 2) {
                write(pcur[1], &i, 4);
            }
        }
        close(pcur[0]);
        close(pcur[1]);
        wait(&status);  // wait child exit
        goto __exit;
    }

    /*children/grandchildren..*/

    while (1) {
        memcpy(pprev, pcur, sizeof(pprev));
        close(pprev[1]);  // NOTE: it must be closed before read, otherwise read will not receive EOF
        if (read(pprev[0], &first_num, 4) == 0) {
            // the last process
            close(pprev[0]);
            goto __exit;
        }
        printf("prime %d\n", first_num);
        pipe(pcur);
        child_pid = fork();
        if (child_pid > 0) {
            while (1) {
                close(pcur[0]);
                if (read(pprev[0], &i, 4) == 0) {
                    close(pcur[1]);
                    close(pprev[0]);
                    wait(&status);  // wait child exit
                    goto __exit;
                }
                if (i % first_num) {
                    write(pcur[1], &i, 4);
                }
            }
        }
    }

__exit:
    // printf("pid %d end\n", getpid());
    exit(0);
}
