#include "common.h"

ssize_t write_all(int fd, void *buf, size_t len)
{
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if(n == -1)
            return -1;
        total += n;
    }
    return total;
}

ssize_t read_all(int fd, void *buf, size_t len)
{
    size_t total = 0;
    while (total < len) {
        ssize_t n = read(fd, buf + total, len - total);
        if(n <= 0)
            return -1;
        total += n;
    }
    return total;
}

