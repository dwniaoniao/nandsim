#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "common.h"
#include "nandsim.h"

char input_file[128] = "input.bin";

int main(int argc, char *argv[])
{
    struct ns_request req;
    req.type = REQ_WRITE;
    req.args.rw_args.blk = 0;
    req.args.rw_args.page = 0;
    req.args.rw_args.offset = 0;
    req.args.rw_args.length = 0;
    int opt;
    while((opt = getopt(argc, argv, "b:p:o:l:f:")) != -1){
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
            case 'f':
                strcpy(input_file, optarg);
                break;
            default:
                fprintf(stderr, 
                "Usage: %s [-b block] [-p page] [-o page offset] [-l length] [-f input file]\n",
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

    FILE *fin = fopen(input_file, "rb");
    if(!fin){
        perror("fopen");
        close(fd);
        return -1;
    }
    uint8_t *buf = (uint8_t *)malloc(req.args.rw_args.length);
    if(buf == NULL){
        perror("malloc");
        close(fd);
        return -1;
    }
    memset((void *)buf, 0, req.args.rw_args.length);
    size_t total = 0;
    while (total < req.args.rw_args.length) {
        size_t n = fread(buf + total, 1, req.args.rw_args.length - total, fin);
        if(!n){
            if(feof(fin)){
                break;
            } else{
                perror("fread");
                fclose(fin);
                close(fd);
                free(buf);
                return -1;
            }
        }
        total += n;
    }

    write_all(fd, &req, sizeof(req));
    write_all(fd, buf, req.args.rw_args.length);
    free(buf);

    struct ns_response resp;
    if(read_all(fd, &resp, sizeof(resp)) != sizeof(resp)){
        fclose(fin);
        close(fd);
        return -1;
    }
    if(resp.status == 0){
        printf("Write success.\n");
    } else{
        printf("Write fail.\n");
    }

    fclose(fin);
    close(fd);
    return 0;
}

