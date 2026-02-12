#ifndef  _COMMON_H_
#define _COMMON_H_

#include <stdio.h>
#include <unistd.h>

ssize_t write_all(int fd, void *buf, size_t len);
ssize_t read_all(int fd, void *buf, size_t len);

#endif