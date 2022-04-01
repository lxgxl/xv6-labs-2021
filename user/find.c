#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

#define PATH_MAX_LEN 512

char is_target(const char *path, const char *target)
{
    const char *s = 0, *e = 0;
    int l = (int)strlen(path);

    e = path + l - 1;

    // skip '/' tail
    while (l > 0 && *e == '/') {
        l--, e--;
    }

    // find the begin of file name
    s = e++;
    while (l > 0 && *s != '/') {
        l--, s--;
    }
    s++;

    // compare filename ?= target
    while (*target && *target == *s) {
        target++, s++;
    }

    return *target == 0 && s == e;
}

int find(const char *path, const char *target)
{
    struct dirent de;
    struct stat st;
    int fd = 0;
    char buf[PATH_MAX_LEN], *p = 0;

    if ((fd = open(path, 0)) < 0) {
        fprintf(2, "find: cannot open %s\n", path);
        return -1;
    }

    if (fstat(fd, &st) < 0) {
        fprintf(2, "find: cannot stat %s\n", path);
        close(fd);
        return -1;
    }

    if (is_target(path, target)) {
        printf("%s\n", path);
    }

    if (st.type == T_DIR) {
        strcpy(buf, path);
        p = buf + strlen(buf);
        *p++ = '/';
        while (read(fd, &de, sizeof(de)) == sizeof(de)) {
            // traverse all file(dir) in path
            if (de.inum == 0
                || strcmp(de.name, ".") == 0  // prevent infinite recursion
                || strcmp(de.name, "..") == 0) {
                continue;
            }
            strcpy(p, de.name);
            find(buf, target);
        }
    }

    close(fd);  // must release fd because there is no enough resource
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(2, "Usage: find path target\n");
        exit(-1);
    }

    find(argv[1], argv[2]);

    exit(0);
}
