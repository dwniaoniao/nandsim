#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stddef.h>
#include "common.h"
#include "nandsim.h"

struct nandsim ns;
struct ns_initializer ns_ini = {DEFAULT_PAGE_SIZE,
                                DEFAULT_OOB_SIZE,
                                DEFAULT_PAGE_PER_BLK,
                                DEFAULT_BLK_NUM};

static int ns_init(struct ns_initializer *init)
{
    ns.page_size = DEFAULT_PAGE_SIZE;
    ns.oob_size = DEFAULT_OOB_SIZE;
    ns.page_per_blk = DEFAULT_PAGE_PER_BLK;
    ns.blk_num = DEFAULT_BLK_NUM;
    if(init != NULL){
        ns.page_size = init->page_size;
        ns.oob_size = init->oob_size;
        ns.page_per_blk = init->page_per_blk;
        ns.blk_num = init->blk_num;
    }

    ns.page_size_oob = ns.page_size + ns.oob_size;
    ns.page_num = ns.blk_num * ns.page_per_blk;
    ns.blk_size = ns.page_size * ns.page_per_blk;
    ns.blk_size_oob = ns.page_size_oob * ns.page_per_blk;
    ns.total_size = ns.blk_size * ns.blk_num;
    ns.total_size_oob = ns.blk_size_oob * ns.blk_num;

    ns.pages = (uint8_t **)malloc(sizeof(uint8_t *) * ns.page_num);
    if(ns.pages == NULL)
        return -1;
    for(size_t i = 0; i < ns.page_num; i++){
        ns.pages[i] = NULL;
    }

    ns.buf = (uint8_t *)malloc(sizeof(uint8_t) * ns.page_size_oob);
    if(ns.buf == NULL)
        return -1;
    return 0;
}

static void ns_free()
{
    if(ns.pages != NULL){
        for(size_t i = 0; i < ns.page_num; i++){
            if(ns.pages[i] != NULL)
                free(ns.pages[i]);
        }
        free(ns.pages);
    }
    if(ns.buf != NULL)
        free(ns.buf);
}

static void ns_display_info()
{
    printf("Total size: %ld\n"
           "Total size with OOB: %ld\n"
           "Block size: %d\n"
           "Block size with OOB: %d\n"
           "Page size: %d\n"
           "Page size with OOB: %d\n"
           "OOB size: %d\n"
           "Block number: %d\n"
           "Page number: %d\n"
           "Page per block: %d\n",
           ns.total_size, ns.total_size_oob, ns.blk_size, ns.blk_size_oob,
           ns.page_size, ns.page_size_oob, ns.oob_size,
           ns.blk_num, ns.page_num, ns.page_per_blk);
}

static int ns_erase_blk(uint32_t blk)
{
    if(blk >= ns.blk_num)
        return -1;
    printf("Erasing block %d\n", blk);
    if(ns.pages != NULL){
        for(size_t i = 0; i < ns.page_per_blk; i++){
            uint8_t *p = ns.pages[blk * ns.page_per_blk + i];
            if(p != NULL){
                free(p);
                ns.pages[blk * ns.page_per_blk + i] = NULL;
            }
        }
    }
    return 0;
}

/*
* Program the specified page of a block with contents
* from the NAND buffer
*/ 
static int ns_prog_page(uint32_t blk, uint32_t page)
{
    if(blk >= ns.blk_num || page >= ns.page_per_blk)
        return -1;
    printf("programming page %d of block %d\n", page, blk);
    uint32_t cur_page = blk * ns.page_per_blk + page;
    if(ns.pages[cur_page] == NULL){
        ns.pages[cur_page] = (uint8_t *)malloc(ns.page_size_oob);
        if(ns.pages[cur_page] == NULL)
            return -1;
        memset((void *)(ns.pages[cur_page]), 0xff, ns.page_size_oob);
        // program opration only turn '1' into '0'
        // so we use bit and instead of memcpy()
        for(size_t i = 0; i < ns.page_size_oob; i++){
            ns.pages[cur_page][i] &= ns.buf[i];
        }
    } else{
        // programing a page contents data, abort.
        printf("Error: trying to pragram a used page.\n");
        return -1;
    }
    return 0;
}

/*
* Fill the NAND buffer with data read from the specified page
*/
static int ns_read_page(uint32_t blk, uint32_t page)
{
    if(blk >= ns.blk_num || page >= ns.page_per_blk)
        return -1;
    printf("Reading page %d of block %d\n", page, blk);
    uint32_t cur_page = blk * ns.page_per_blk + page;
    if(ns.pages[cur_page] == NULL){
        memset((void *)ns.buf, 0xff, ns.page_size_oob);
    } else{
        memcpy((void *)ns.buf, (void *)ns.pages[cur_page], ns.page_size_oob);
    }
    return 0;
}

static int ns_write_buf(uint8_t *buf, size_t off, size_t len)
{
    if(off >= ns.page_size_oob)
        return -1;
    if(len > ns.page_size_oob - off)
        return -1;
    memcpy((void *)(ns.buf + off), (void *)buf, len);
    return 0;
}

static int ns_read_buf(uint8_t *buf, size_t off, size_t len)
{
    if(off >= ns.page_size_oob)
        return -1;
    if(len > ns.page_size_oob - off)
        return -1;
    memcpy((void *)buf, (void *)(ns.buf + off), len);
    return 0;
}

static void ns_clear_buf()
{
    memset((void *)ns.buf, 0xff, ns.page_size_oob);
}

static void handle_erase_req(struct ns_req_erase_args *args,
                             struct ns_response *resp)
{
    resp->status = 0;
    uint32_t blk_num = args->num ? args->num : ns.blk_num - args->blk;
    for(uint32_t i = args->blk; i < args->blk + blk_num; i++){
        if(ns_erase_blk(i) == -1)
            resp->status = -1;
    }
}

static void handle_write_req(uint8_t *buf,
                             struct ns_req_rw_args *args,
                             struct ns_response *resp)
{
    uint64_t total = args->length;
    uint64_t wrote = 0;
    uint32_t off = args->offset;
    uint32_t blk = args->blk;
    uint32_t page = args->page;
    resp->status = 0;
    if(total > ns.total_size_oob ||
       off >= ns.page_size_oob ||
       blk >= ns.blk_num ||
       page >= ns.page_per_blk){
        resp->status = -1;
        return;
    }
    while (total) {
        wrote = total > ns.page_size_oob - off ? ns.page_size_oob - off : total;
        total -= wrote;
        ns_clear_buf();
        if(ns_write_buf(buf, off, wrote) == -1){
            resp->status = -1;
            return;
        }
        if(ns_prog_page(blk, page) == -1){
            resp->status = -1;
            return;
        }
        page++;
        if(page == ns.page_per_blk){
            page = 0;
            blk++;
        }
        off = 0;
        buf += wrote;
    }
}

static void handle_read_req(uint8_t *buf,
                            struct ns_req_rw_args *args,
                            struct ns_response *resp)
{
    uint64_t total = args->length;
    uint64_t recv = 0;
    uint32_t off = args->offset;
    uint32_t blk = args->blk;
    uint32_t page = args->page;
    resp->status = 0;
    resp->length = 0;
    if(total > ns.total_size_oob ||
       off >= ns.page_size_oob ||
       blk >= ns.blk_num ||
       page >= ns.page_per_blk){
        resp->status = -1;
        return;
    }
    while (total) {
        recv = total > ns.page_size_oob - off ? ns.page_size_oob - off : total;
        total -= recv;
        if(ns_read_page(blk, page) == -1){
            resp->status = -1;
            return;
        }
        if(ns_read_buf(buf, off, recv) == -1){
            resp->status = -1;
            return;
        }
        resp->length += recv;
        page++;
        if(page == ns.page_per_blk){
            page = 0;
            blk++;
        }
        off = 0;
        buf += recv;
    }
}
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void *client_handler(void *arg)
{
    int fd = *(int *)arg;
    free(arg);

    struct ns_request req;
    struct ns_response resp;
    resp.status = 0;
    resp.length = 0;
    uint8_t *buf = NULL;
    if(read_all(fd, &req, sizeof(req)) != sizeof(req))
        goto out;
    pthread_mutex_lock(&mutex);
    switch (req.type) {
        case REQ_ERASE:
            handle_erase_req(&(req.args.erase_args), &resp);
            break;
        case REQ_READ:
            buf = (uint8_t *)malloc(sizeof(uint8_t) * req.args.rw_args.length);
            if(buf == NULL){
                resp.status = -1;
                break;
            }
            handle_read_req(buf, &req.args.rw_args, &resp);
            break;
        case REQ_WRITE:
            buf = (uint8_t *)malloc(sizeof(uint8_t) * req.args.rw_args.length);
            if(buf == NULL){
                resp.status = -1;
                break;
            }
            if(read_all(fd, (void *)buf, req.args.rw_args.length) !=
               req.args.rw_args.length){
                resp.status = -1;
                break;
            }
            handle_write_req(buf, &req.args.rw_args, &resp);
            break;
        default:
            resp.status = -1;
            break;
    }
    write_all(fd, &resp, sizeof(resp));
    if(req.type == REQ_READ && buf != NULL){
        write_all(fd, buf, resp.length);
    }
    if(buf != NULL) free(buf);
    pthread_mutex_unlock(&mutex);
out:
    close(fd);
    return NULL;
}

int main(int argc, char *argv[])
{
    int opt;
    while((opt = getopt(argc, argv, "b:p:n:o:")) != -1){
        switch (opt) {
            case 'b':
                ns_ini.blk_num = strtoul(optarg, NULL, 10);
                break;
            case 'p':
                ns_ini.page_per_blk = strtoul(optarg, NULL, 10);
                break;
            case 'n':
                ns_ini.page_size = strtoul(optarg, NULL, 10);
                break;
            case 'o':
                ns_ini.oob_size = strtoul(optarg, NULL, 10);
                break;
            default:
                fprintf(stderr, 
                "Usage: %s [-b block number] [-p page per block] [-n page size] [-o oob size]\n",
                        argv[0]);
                return -1;
        }
    }

    ns_init(&ns_ini);
    ns_display_info();

    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un addr = {0};
    unlink(SOCK_PATH);
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);
    if(bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1){
        close(server_fd);
        ns_free();
        return -1;
    }
    listen(server_fd, 10);
    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        int *pfd = (int *)malloc(sizeof(int));
        *pfd = client_fd;
        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, pfd);
        pthread_detach(tid);
    }
    close(server_fd);
    ns_free();
    return 0;
}
