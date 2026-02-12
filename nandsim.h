#ifndef _NANDSIM_H_
#define _NANDSIM_H_

#include <stdint.h>

#define SOCK_PATH "/tmp/nandsim.sock"

#define DEFAULT_PAGE_SIZE 512
#define DEFAULT_OOB_SIZE  0
#define DEFAULT_PAGE_PER_BLK 128
#define DEFAULT_BLK_NUM   256

#define REQ_ERASE 0x1
#define REQ_WRITE 0x2
#define REQ_READ  0x3

struct nandsim{
    uint64_t total_size;
    uint32_t blk_size;
    uint32_t page_size;
    uint32_t oob_size;
    uint32_t blk_size_oob;  // block size including OOB
    uint32_t page_size_oob; // page size including OOB
    uint64_t total_size_oob; // total flash size including OOB
    uint32_t blk_num;
    uint32_t page_num;  // total number of pages
    uint32_t page_per_blk;
    uint8_t **pages;    // pages array
    uint8_t *buf;       // buffer for page + OOB
};

struct ns_initializer{
    uint32_t page_size;
    uint32_t oob_size;
    uint32_t page_per_blk;
    uint32_t blk_num;
};

struct ns_req_erase_args{
    uint32_t blk;
    uint32_t num;
};

struct ns_req_rw_args{
    uint32_t blk;
    uint32_t page;
    uint32_t offset;
    uint64_t length;
};

union ns_req_args{
    struct ns_req_erase_args erase_args;
    struct ns_req_rw_args rw_args;
};

struct ns_request{
    uint32_t type;
    union ns_req_args args;
};

struct ns_response{
    int32_t status;
    uint64_t length;
};

#endif

