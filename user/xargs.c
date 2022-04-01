#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

#define MAX_ARG_LEN 512
#define MAXARGS 10

int read_line(int fd, char *buf, int sz)
{
    int i = 0;

    for (i = 0; i < sz; ++i) {
        if (read(fd, buf + i, 1) == 0 || buf[i] == '\n') {
            buf[i] = 0;
            return i;
        }
    }

    buf[sz - 1] = 0;
    return sz - 1;
}

int xargs(int argc, char **argv)
{
    char line[MAX_ARG_LEN];
    char *cmd_arg[MAXARGS] = {0};
    int i = 0;

    cmd_arg[0] = argv[1];
    for (i = 2; i < argc; ++i) {
        cmd_arg[i - 1] = argv[i];
    }

    while (read_line(0, line, MAX_ARG_LEN)) {
        cmd_arg[argc - 1] = line;
        if (fork() == 0) {
            // NOTE: exec() will take over control, and will not return if it succeed
            exec(cmd_arg[0], cmd_arg);
            fprintf(2, "exec error\n");
            exit(1);
        }
        wait(0);
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(2, "Usage: xargs command args...\n");
        exit(1);
    }

    if (xargs(argc, argv)) {
        fprintf(2, "xargs exec failed\n");
        exit(1);
    }

    exit(0);
}