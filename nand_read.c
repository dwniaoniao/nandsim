#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "common.h"
#include "nandsim.h"

int main(int argc, char *argv[])
{
    struct ns_request req;
    req.type = REQ_READ;
    req.args.rw_args.blk = 0;
    req.args.rw_args.page = 0;
    req.args.rw_args.offset = 0;
    req.args.rw_args.length = 0;
    int opt;
    while((opt = getopt(argc, argv, "b:p:o:l:")) != -1){
        switch (opt) {
            case 'b':
                req.args.rw_args.blk  = strtoul(optarg, NULL, 10);
                break;
            case 'p':
                req.args.rw_args.page = strtoul(optarg, NULL, 10);
                break;
            case 'o':
                req.args.rw_args.offset = strtoul(optarg, NULL, 10);
                break;
            case 'l':
                req.args.rw_args.length = strtoul(optarg, NULL, 10);
                break;
            default:
                fprintf(stderr, 
                "Usage: %s [-b block] [-p page] [-o page offset] [-l length]\n",
                        argv[0]);
                return -1;
        }
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);
    if(connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1){
        perror("Error: connect");
        close(fd);
        return -1;
    }

    write_all(fd, &req, sizeof(req));

    struct ns_response resp;
    if(read_all(fd, &resp, sizeof(resp)) != sizeof(resp)){
        close(fd);
        return -1;
    }

    if(resp.status == 0){
        uint8_t *buf = (malloc(resp.length));
        if(buf == NULL){
            close(fd);
            return -1;
        }
        if(read_all(fd, buf, resp.length) != resp.length){
            close(fd);
            free(buf);
            return -1;
        }
        for(size_t i = 0; i < resp.length; i++){
            if(i % 16 == 0){
                putchar('\n');
            }
            printf("%3x", buf[i]);
        }
        putchar('\n');
        printf("Read success.\n");
        printf("Length: %ld\n", resp.length);
        free(buf);
    } else{
        printf("Read fail.\n");
    }

    close(fd);
    return 0;
}

