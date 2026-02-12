#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include "common.h"
#include "nandsim.h"

int main(int argc, char *argv[])
{
    if(argc < 3){
        fprintf(stderr, "Usage: %s <starting block> <block number>\n", argv[0]); 
        return -1;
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
    struct ns_request req;
    req.type = REQ_ERASE;
    uint32_t blk = strtoul(argv[1], NULL, 10);
    uint32_t blk_num = strtoul(argv[2], NULL, 10);
    req.args.erase_args.blk = blk;
    req.args.erase_args.num = blk_num;

    write_all(fd, &req, sizeof(req));

    struct ns_response resp;
    if(read_all(fd, &resp, sizeof(resp)) != sizeof(resp)){
        close(fd);
        return -1;
    }
    if(resp.status == 0){
        printf("Erase success.\n");
    } else{
        printf("Erase fail.\n");
    }

    close(fd);
    return 0;
}

