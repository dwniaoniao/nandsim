#include <arpa/inet.h>
#include <endian.h>
#include <fcntl.h>
#include <linux/nbd.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <pthread.h>
#include "common.h"
#include "ftl.h"

static void *nbd_worker(void *arg)
{
    int sock = *(int *)arg;

    while (1) {
        struct nbd_request req;
        struct nbd_reply resp;

        if (read_all(sock, &req, sizeof(req)) == -1)
            break;

        req.from = be64toh(req.from);
        req.len  = be32toh(req.len);

        resp.magic = htobe32(NBD_REPLY_MAGIC);
        resp.error = htonl(0);
        memcpy(resp.handle, req.handle, sizeof(req.handle));

        uint8_t *buf = NULL;
        switch (be32toh(req.type)) {
            case NBD_CMD_READ:
                if (req.from % SECTOR_SIZE || req.len % SECTOR_SIZE) {
                    resp.error = htonl(EINVAL);
                    write_all(sock, &resp, sizeof(resp));
                    break;
                }
                buf = malloc(req.len);
                if(buf == NULL){
                    resp.error = htonl(EIO);
                    write_all(sock, &resp, sizeof(resp));
                    break;
                }
                memset((void *)buf, 0, req.len);
                read_lsec_seq(buf, req.from / SECTOR_SIZE, req.len / SECTOR_SIZE);
                write_all(sock, &resp, sizeof(resp));
                write_all(sock, buf, req.len);
                break;

            case NBD_CMD_WRITE:
                if (req.from % SECTOR_SIZE || req.len % SECTOR_SIZE) {
                    resp.error = htonl(EINVAL);
                    write_all(sock, &resp, sizeof(resp));
                    break;
                }
                buf = malloc(req.len);
                if(buf == NULL){
                    resp.error = htonl(EIO);
                    write_all(sock, &resp, sizeof(resp));
                    break;
                }
                read_all(sock, buf, req.len);
                if(write_lsec_seq(buf, req.from / SECTOR_SIZE, req.len / SECTOR_SIZE) == 0xff){
                    resp.error = htonl(EIO);
                }
                write_all(sock, &resp, sizeof(resp));
                break;

            case NBD_CMD_DISC:
                return NULL;

            case NBD_CMD_FLUSH:
                write_all(sock, &resp, sizeof(resp));
                break;

            default:
                resp.error = htonl(EINVAL);
                write_all(sock, &resp, sizeof(resp));
                break;
        }
        if(buf != NULL)
            free(buf);
    }

    return NULL;
}

int main()
{
    if(ftl_init() == -1)
        return 1;

    int nbd, socks[2];
    pthread_t tid;

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, socks) < 0) {
        perror("socketpair");
        return 1;
    }

    nbd = open("/dev/nbd0", O_RDWR);
    if (nbd < 0) {
        perror("open /dev/nbd0");
        return 1;
    }

    if (ioctl(nbd, NBD_SET_SIZE, get_capacity() * SECTOR_SIZE) < 0) {
        perror("NBD_SET_SIZE");
        return 1;
    }

    if (ioctl(nbd, NBD_SET_BLKSIZE, SECTOR_SIZE) < 0) {
        perror("NBD_SET_BLKSIZE");
        return 1;
    }

    if (ioctl(nbd, NBD_SET_SOCK, socks[0]) < 0) {
        perror("NBD_SET_SOCK");
        return 1;
    }

    pthread_create(&tid, NULL, nbd_worker, &socks[1]);

    if (ioctl(nbd, NBD_DO_IT) < 0) {
        perror("NBD_DO_IT");
    }

    ioctl(nbd, NBD_CLEAR_SOCK);
    ioctl(nbd, NBD_CLEAR_QUE);

    close(nbd);
    close(socks[0]);
    close(socks[1]);

    return 0;
}
